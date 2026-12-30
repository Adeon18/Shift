//! Boots the REAL engine (window hidden, sync-validation forced on) and
//! tests a full engine run.
//! Suite tag: [app] (filter with: shift_tests -ts=*[app]*). Needs a GPU + driver.
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/packing.hpp>

#include "ShiftEngine.hpp"
#include "Config/EngineConfig.hpp"
#include "Graphics/DrawItem.hpp"
#include "Graphics/Managers/GlobalResourceSet.hpp"
#include "Graphics/Managers/MaterialManager.hpp"
//! For CollectSubtreeMaterials, the ImGui-free half of the Materials panel's selection filter
#include "Graphics/UI/MaterialsPanel.hpp"
#include "Graphics/Managers/PipelineManager.hpp"
#include "Graphics/Managers/MeshManager.hpp"
#include "Graphics/ScenePicker.hpp"
#include "Graphics/RenderScene.hpp"
#include "Graphics/Systems/CaptureSystem.hpp"
#include "Graphics/Managers/TextureManager.hpp"
#include "Graphics/RHI/Common/Capabilities.hpp"
#include "Graphics/Shared/GPUShared.h"
#include "Input/Keyboard.hpp"
#include "Scene/ShiftScene.hpp"
#include "Utility/UtilStandard.hpp"

#include <GLFW/glfw3.h>

namespace {
    //! Determinism policy: tests never depend on FPSTimer's real-time pacing
    constexpr float FIXED_DT = 1.0f / 60.0f;

    //! Largest absolute element difference between two matrices. Matrix equality needs a
    //! tolerance: viewProj is composed once on the CPU and recomposed here from its own factors
    float MaxAbsDiff(const glm::mat4& lhs, const glm::mat4& rhs) {
        float worst = 0.0f;
        for (int col = 0; col < 4; ++col) {
            for (int row = 0; row < 4; ++row) {
                worst = std::max(worst, std::fabs(lhs[col][row] - rhs[col][row]));
            }
        }
        return worst;
    }

    float MaxAbs(const glm::mat4& matrix) {
        return MaxAbsDiff(matrix, glm::mat4(0.0f));
    }

    //! Everything RenderScene::Extract produced, checked against the meshes it came from.
    //! A free function rather than a block inside the case so an early bail is safe: a `return`
    //! from the case itself would skip engine.Cleanup() and tear the RHI down with work still in
    //! flight, burying one honest failure under a wall of validation errors and a VMA abort
    void CheckExtractedFrame(Shift::Graphics::Renderer& renderer, const Shift::ShiftScene& shiftScene) {
        auto& meshes = renderer.GetMeshManager();
        const auto& scene = renderer.GetRenderScene();
        const auto& objects = scene.GetObjects();
        const auto& items = scene.GetDrawItems();
        const Shift::Graphics::RenderSceneStats& stats = scene.GetStats();

        //! Every node carrying a mesh, walked in the same view order extraction walks
        struct MeshNode {
            Shift::Graphics::MeshHandle mesh;
            glm::mat4 world;
        };
        std::vector<MeshNode> meshNodes;
        const auto meshView = shiftScene.GetRegistry().view<const Shift::MeshProperty>();
        for (const Shift::NodeID node : meshView) {
            meshNodes.push_back({meshView.get<const Shift::MeshProperty>(node).mesh, shiftScene.GetWorld(node)});
        }

        REQUIRE_MESSAGE(!meshNodes.empty(), "the boot scene uploaded no meshes at all");
        CHECK_MESSAGE(meshes.GetUsedVertices() > 0, "the merged vertex streams hold nothing");
        CHECK_MESSAGE(meshes.GetUsedIndices() > 0, "the merged index buffer holds nothing");

        //! Everything below reads what Extract produced, so an unwritten Extract fails here rather
        //! than in twenty confusing places downstream
        const bool extractionRan = !objects.empty() && !items.empty();
        CHECK_MESSAGE(extractionRan,
                      "extraction produced nothing: RenderScene::Extract is not filling the object "
                      "array or the draw list");
        if (!extractionRan) {
            MESSAGE("skipping the remaining extraction checks; teardown still runs cleanly");
            return;
        }

        //! Every check below indexes one array with the other's index, so a mismatch here does not
        //! just fail once - it turns every later comparison into a draw item checked against an
        //! unrelated mesh. Bail on the one real failure instead of reporting a dozen fake ones
        const bool oneObjectPerMeshNode = objects.size() == meshNodes.size();
        CHECK_MESSAGE(oneObjectPerMeshNode,
                      "one ObjectData per mesh node is the whole contract; a mismatch means "
                      "extraction skipped or duplicated one");
        if (!oneObjectPerMeshNode) { return; }
        CHECK(stats.objects == static_cast<uint32_t>(objects.size()));
        CHECK(stats.drawCalls == static_cast<uint32_t>(items.size()));

        const Shift::GPU::ObjectData* ringObjects = renderer.GetObjectData(0);
        REQUIRE_MESSAGE(ringObjects != nullptr, "object ring slot 0 does not resolve");

        for (size_t i = 0; i < objects.size(); ++i) {
            CAPTURE(i);
            const Shift::Graphics::Mesh* mesh = meshes.Get(meshNodes[i].mesh);
            REQUIRE_MESSAGE(mesh != nullptr, "a mesh node points at no mesh");

            CHECK_MESSAGE(mesh->vertexRange.count > 0, "a mesh was uploaded with no vertices");
            CHECK_MESSAGE(mesh->indexRange.count > 0, "a mesh was uploaded with no indices");
            CHECK_MESSAGE(!mesh->submeshes.empty(), "a mesh was uploaded with no submeshes");

            //! The composed node transform times the framing transform, so a zeroed slot shows up
            CHECK(MaxAbs(objects[i].model) > 0.0f);
            CHECK(objects[i].boundsSphere.w > 0.0f);

            //! boundsSphere is WORLD space, so its radius must carry the node's world scale.
            //! Checking only that it is positive passes for a radius that was never scaled at all
            //! - and an over-large radius stays invisible until P4.4's cull under-rejects.
            //! Largest basis vector, not the first: a composed node transform may be non-uniform
            const glm::mat4& xform = meshNodes[i].world;
            const float worldScale = std::max({glm::length(glm::vec3(xform[0])),
                                               glm::length(glm::vec3(xform[1])),
                                               glm::length(glm::vec3(xform[2]))});
            CHECK_MESSAGE(std::fabs(objects[i].boundsSphere.w - mesh->bounds.sphere.w * worldScale) < 1e-3f,
                          "the world-space bounds radius does not equal the mesh radius times the "
                          "node's world scale");

            //! The extracted array is what the ring receives, byte for byte
            CHECK(MaxAbsDiff(ringObjects[i].model, objects[i].model) == 0.0f);
        }

        //! Every draw reaches its objects through its run in the submesh instance list
        const std::vector<uint32_t>& list = scene.GetSubmeshInstances();
        std::vector<bool> listCovered(list.size(), false);
        uint32_t instanceTotal = 0;
        bool anyInstanced = false;
        for (const Shift::Graphics::DrawItem& item : items) {
            CHECK(item.instanceCount > 0u);
            const bool runInList = static_cast<size_t>(item.firstSubmeshInstance) + item.instanceCount <= list.size();
            REQUIRE_MESSAGE(runInList, "a draw's run reaches past the end of the submesh instance list");

            for (uint32_t k = 0; k < item.instanceCount; ++k) {
                const uint32_t entryIndex = item.firstSubmeshInstance + k;
                CHECK_MESSAGE(!listCovered[entryIndex], "two draws' runs overlap in the submesh instance list");
                listCovered[entryIndex] = true;

                const uint32_t objectIndex = list[entryIndex] & Shift::GPU::SUBMESH_INSTANCE_OBJECT_MASK;
                REQUIRE_MESSAGE(objectIndex < objects.size(),
                                "a submesh instance entry addresses an object that does not exist");
                const Shift::Graphics::Mesh* mesh = meshes.Get(meshNodes[objectIndex].mesh);
                REQUIRE(mesh != nullptr);

                //! Every draw passes vertexOffset = 0, so THIS is the only thing that puts a mesh's
                //! vertices at the right place in the merged streams. Checked per instance: a run
                //! grouping two different meshes draws one of them with the other's geometry
                CHECK_MESSAGE(item.meshVertexBase == mesh->vertexRange.first,
                              "PushConstants::meshVertexBase does not match where an instance's mesh landed");

                //! firstIndex is absolute in the merged buffer: the mesh's base plus the submesh's own
                //! offset. Missing the base and the draw reads a neighbouring mesh's triangles
                CHECK(item.firstIndex >= mesh->indexRange.first);
                const bool insideMesh =
                        item.firstIndex + item.indexCount <= mesh->indexRange.first + mesh->indexRange.count;
                CHECK_MESSAGE(insideMesh, "a draw item's index range runs past an instance's own mesh");
            }
            CHECK(item.indexCount > 0u);

            //! The index the pixel shader addresses the material ring with. Past the end it reads
            //! whatever else is in the slot, with no descriptor for validation to bounds-check
            CHECK_MESSAGE(item.materialIndex < renderer.GetMaterialManager().GetCount(),
                          "a draw item addresses a material that was never registered");
            CHECK_MESSAGE(Shift::Graphics::HasPass(item.passMask, Shift::Graphics::EPassBit::Forward),
                          "a draw item is in no pass, so nothing would ever record it");

            instanceTotal += item.instanceCount;
            anyInstanced = anyInstanced || item.instanceCount > 1u;
        }
        CHECK(stats.instances == instanceTotal);

        //! The runs tile the list, so no entry is uploaded that no draw reads
        CHECK_MESSAGE(instanceTotal == list.size(), "the submesh instance list holds entries no draw covers");

        //! Every submesh of every mesh node is either drawn exactly once or counted as culled.
        //! This is the identity that catches a cull which loses instances or double-counts them -
        //! a bare "culled > 0" passes just as happily when the test rejects the whole scene
        size_t submeshTotal = 0;
        for (const MeshNode& meshNode : meshNodes) {
            const Shift::Graphics::Mesh* mesh = meshes.Get(meshNode.mesh);
            REQUIRE(mesh != nullptr);
            submeshTotal += mesh->submeshes.size();

            //! The cull reads these, and a zero radius culls the whole scene - which reads as a
            //! black viewport rather than as a bounds bug. Unread by anything until P4.4b slice 2
            for (const Shift::Graphics::MeshSubmesh& submesh : mesh->submeshes) {
                CHECK_MESSAGE(submesh.bounds.sphere.w > 0.0f,
                              "a submesh carries a zero-radius bounds sphere, so the frustum test "
                              "can only ever reject it");
            }
        }
        const bool everySubmeshAccountedFor = list.size() + stats.culled == submeshTotal;
        CHECK_MESSAGE(everySubmeshAccountedFor,
                      "drawn instances plus culled instances do not add up to every submesh of "
                      "every mesh node");

        //! The skull copies share their meshes, so their parts must collapse into instanced draws
        CHECK_MESSAGE(anyInstanced, "no draw has instanceCount > 1: nodes sharing a mesh are not being instanced");

        //! The extracted list is what the ring receives, entry for entry
        const uint32_t* ringList = renderer.GetSubmeshInstances(0);
        REQUIRE_MESSAGE(ringList != nullptr, "submesh instance ring slot 0 does not resolve");
        const bool ringListMatches = std::equal(list.begin(), list.end(), ringList);
        CHECK_MESSAGE(ringListMatches, "the submesh instance ring slot differs from the extracted list");

        //! Sorted by sortKey, which is what makes P4.4's collapse a single linear scan
        const bool sorted = std::is_sorted(items.begin(), items.end(),
            [](const Shift::Graphics::DrawItem& a, const Shift::Graphics::DrawItem& b) {
                return a.sortKey < b.sortKey;
            });
        CHECK_MESSAGE(sorted, "the draw list is not sorted by sortKey");

        //! Every vertex the allocator handed out belongs to exactly one mesh. Summed over UNIQUE
        //! meshes, not nodes: several nodes may share one mesh, which is the whole point
        //! of uploading meshes once and placing them per node
        std::vector<uint32_t> uniqueMeshSlots;
        uint32_t vertexTotal = 0;
        for (const MeshNode& meshNode : meshNodes) {
            const uint32_t slot = meshNode.mesh.slotIdx;
            if (std::find(uniqueMeshSlots.begin(), uniqueMeshSlots.end(), slot) != uniqueMeshSlots.end()) {
                continue;
            }
            uniqueMeshSlots.push_back(slot);
            const Shift::Graphics::Mesh* mesh = meshes.Get(meshNode.mesh);
            REQUIRE(mesh != nullptr);
            vertexTotal += mesh->vertexRange.count;
        }
        CHECK_MESSAGE(vertexTotal == meshes.GetUsedVertices(),
                      "the allocator has handed out a different number of vertices than the meshes "
                      "actually hold, so a range leaked or was double-counted");

        //! With more than one mesh they cannot all start at vertex 0, which is what makes the mesh
        //! base load-bearing rather than trivially correct. The committed skull is four meshes, so
        //! this holds without the downloaded helmet
        if (meshNodes.size() > 1) {
            const Shift::Graphics::Mesh* first = meshes.Get(meshNodes[0].mesh);
            const Shift::Graphics::Mesh* second = meshes.Get(meshNodes[1].mesh);
            REQUIRE(first != nullptr);
            REQUIRE(second != nullptr);
            //! Either order: the view walks nodes newest-first, not in upload order
            const auto& a = first->vertexRange;
            const auto& b = second->vertexRange;
            const bool disjoint = a.first + a.count <= b.first || b.first + b.count <= a.first;
            const bool notBothAtZero = a.first != 0u || b.first != 0u;
            CHECK_MESSAGE(notBothAtZero,
                          "both meshes start at vertex 0: the suballocator handed out the same range twice");
            CHECK_MESSAGE(disjoint, "two meshes overlap in the merged vertex streams");
        } else {
            MESSAGE("the boot scene holds a single mesh, so a non-zero mesh base vertex went "
                    "untested this run");
        }

        //! Lights are their own walk with no culling, so one LightData per LightProperty node exactly
        const std::vector<Shift::GPU::LightData>& lights = scene.GetLights();
        const auto lightView = shiftScene.GetRegistry().view<const Shift::LightProperty>();
        CHECK_MESSAGE(lights.size() == lightView.size(),
                      "extraction produced a different number of lights than the scene carries");
        CHECK(stats.lights == static_cast<uint32_t>(lights.size()));

        //! The shader loops to lightCount over lightBufferRef, so both halves have to arrive
        const Shift::GPU::FrameConstants* frameConstants = renderer.GetFrameConstants(0);
        REQUIRE_MESSAGE(frameConstants != nullptr, "frame constants ring slot 0 does not resolve");
        CHECK_MESSAGE(frameConstants->lightBufferRef != 0u,
                      "the light buffer address never reached the shader, so no light is readable");
        CHECK_MESSAGE(frameConstants->lightCount == static_cast<uint32_t>(lights.size()),
                      "the shader's light count disagrees with what the ring was filled with");

        for (const Shift::GPU::LightData& light : lights) {
            //! A direction off a degenerate basis is NaN, and NaN shading reaches every pixel, not one
            const bool directionNormalized = std::abs(glm::length(light.direction) - 1.0f) < 1e-3f;
            CHECK_MESSAGE(directionNormalized, "a light's world direction is not unit length");

            if (light.type != Shift::GPU::ELightType::Spot) { continue; }
            //! Cosine decreases with angle, so the inner cone's is the LARGER value. What this
            //! catches is an INVERTED pair - extraction's clamp is what keeps them apart, and the
            //! boot cones are nowhere near degenerate, so removing that clamp would NOT turn this red
            const bool coneUsable = light.spotAngles.x - light.spotAngles.y > 0.0f;
            CHECK_MESSAGE(coneUsable, "a spot light's cone cosines are inverted or equal, so its falloff divides by <= 0");
        }
    }

    //! The selection highlight: ONE box per selected root, covering that root's whole subtree.
    //! Checked by CONTAINMENT rather than by recomputing the box - an independent re-fold of the 8
    //! corners would be a line-for-line copy of the implementation, testing it against itself.
    //! Gathering centres and testing membership is a different computation off the same inputs
    void CheckSelectionBoxes(Shift::Graphics::Renderer& renderer, const Shift::ShiftScene& shiftScene,
                             Shift::NodeID selected) {
        const std::vector<Shift::Graphics::SelectionBox>& boxes = renderer.GetSelectionBoxSystem().GetBoxes();

        std::vector<glm::vec3> meshCentres;
        std::vector<Shift::NodeID> stack{selected};
        while (!stack.empty()) {
            const Shift::NodeID node = stack.back();
            stack.pop_back();
            if (const Shift::MeshProperty* meshProperty = shiftScene.GetProperty<Shift::MeshProperty>(node)) {
                if (const Shift::Graphics::Mesh* mesh = renderer.GetMeshManager().Get(meshProperty->mesh)) {
                    const glm::vec4 localCentre{glm::vec3(mesh->bounds.sphere), 1.0f};
                    meshCentres.push_back(glm::vec3(shiftScene.GetWorld(node) * localCentre));
                }
            }
            for (const Shift::NodeID child : shiftScene.GetChildren(node)) { stack.push_back(child); }
        }

        //! A root with no mesh under it gets no box at all rather than a degenerate one
        if (meshCentres.empty()) {
            CHECK_MESSAGE(boxes.empty(), "a selected node with no mesh under it still produced a box");
            return;
        }

        const bool oneBox = boxes.size() == 1;
        CHECK_MESSAGE(oneBox, "one selected root must produce exactly one box: the subtree is unioned, "
                              "not boxed per mesh node");
        if (!oneBox) { return; }

        const Shift::Graphics::SelectionBox& box = boxes[0];
        //! An inverted or zero box draws nothing, which on screen reads as "selection is broken"
        const bool ordered = box.max.x >= box.min.x && box.max.y >= box.min.y && box.max.z >= box.min.z;
        CHECK_MESSAGE(ordered, "a selection box came out inverted");
        const glm::vec3 extent = box.max - box.min;
        const bool hasSize = extent.x > 0.0f || extent.y > 0.0f || extent.z > 0.0f;
        CHECK_MESSAGE(hasSize, "a selection box has zero size on every axis, so it would draw nothing");

        for (const glm::vec3& centre : meshCentres) {
            const bool inside = glm::all(glm::greaterThanEqual(centre, box.min))
                             && glm::all(glm::lessThanEqual(centre, box.max));
            CHECK_MESSAGE(inside, "a mesh in the selected subtree sits outside the selection box");
        }
    }

    //! The material path end to end: MaterialManager -> this frame's ring slot -> the address the
    //! shader reads it through. Values are checked against what the committed assets actually
    //! declare, because every structural check here also passes for a zeroed MaterialData
    void CheckMaterials(Shift::Graphics::Renderer& renderer) {
        const Shift::Graphics::MaterialManager& materials = renderer.GetMaterialManager();
        const std::vector<Shift::GPU::MaterialData>& cpuMaterials = materials.GetMaterials();
        const std::vector<Shift::Graphics::DrawItem>& items = renderer.GetRenderScene().GetDrawItems();

        const bool defaultRegistered = materials.GetCount() >= 1u;
        CHECK_MESSAGE(defaultRegistered, "not even the default material was registered");
        if (!defaultRegistered) { return; }

        //! Every drawn material must be a real one - a draw on the default means its model's
        //! material never reached the mesh. The exact-count check that stood beside this was
        //! deleted at 5b: it pinned the boot scene's material count, which an appended model moves
        std::vector<uint32_t> used;
        used.reserve(items.size());
        for (const Shift::Graphics::DrawItem& item : items) { used.push_back(item.materialIndex); }
        std::sort(used.begin(), used.end());
        used.erase(std::unique(used.begin(), used.end()), used.end());
        for (const uint32_t index : used) {
            CHECK_MESSAGE(index != Shift::Graphics::DEFAULT_MATERIAL_INDEX,
                          "a draw fell back to the default material, so its model's material never "
                          "reached the mesh");
        }

        //! A conversion that returns a zeroed MaterialData would leave every structural check above
        //! green and render black. The helmet declares emissiveFactor 1,1,1 and the skull leaves it
        //! at the glTF default, so the two together separate a real conversion from a stub
        bool anyEmissive = false;
        for (const Shift::GPU::MaterialData& material : cpuMaterials) {
            CHECK_MESSAGE(glm::length(glm::vec3(material.baseColorFactor)) > 0.0f,
                          "a material has a black base color factor, which is not what any glTF "
                          "default or committed asset declares");
            anyEmissive = anyEmissive || glm::length(material.emissiveFactor) > 0.0f;
        }
        CHECK_MESSAGE(anyEmissive,
                      "no material carries an emissive factor, but the committed helmet declares "
                      "emissiveFactor 1,1,1 - the MaterialDesc conversion is not reading it");

        //! What the CPU array holds is what the frame's slot holds, byte for byte
        const Shift::GPU::MaterialData* ringMaterials = renderer.GetMaterialData(0);
        CHECK_MESSAGE(ringMaterials != nullptr, "material ring slot 0 does not resolve");
        if (ringMaterials == nullptr) { return; }
        CHECK_MESSAGE(std::memcmp(ringMaterials, cpuMaterials.data(),
                                  cpuMaterials.size() * sizeof(Shift::GPU::MaterialData)) == 0,
                      "the material ring slot does not mirror the manager's array");

        //! Each frame in flight reads its OWN slot. One shared address would put a mid-frame edit
        //! into a slot the GPU is still reading
        const Shift::GPU::FrameConstants* first = renderer.GetFrameConstants(0);
        CHECK_MESSAGE(first != nullptr, "frame slot 0 has no frame constants");
        if (first == nullptr) { return; }
        CHECK_MESSAGE(first->materialBufferRef != 0u,
                      "FrameConstants::materialBufferRef is still null, so the shader has no "
                      "material array to read");
        if constexpr (Shift::Conf::SHIFT_MAX_FRAMES_IN_FLIGHT > 1) {
            const Shift::GPU::FrameConstants* second = renderer.GetFrameConstants(1);
            CHECK_MESSAGE(second != nullptr, "frame slot 1 has no frame constants");
            if (second != nullptr) {
                CHECK_MESSAGE(first->materialBufferRef != second->materialBufferRef,
                              "two frames in flight point at the same material slot");
            }
        }
    }

    //! A material's texture slots are the file's own bindless indices where the file declares one,
    //! and the slot's own semantic DEFAULT where it does not. Landing on the placeholder means a
    //! load genuinely failed - keeping those two answers apart is what this batch bought, and the
    //! colorspace half is the only check that separates "a texture was bound" from "the right
    //! decode was applied"
    void CheckMaterialTextures(Shift::Graphics::Renderer& renderer) {
        Shift::Graphics::TextureManager& textures = renderer.GetTextureManager();
        const std::vector<Shift::GPU::MaterialData>& materials =
                renderer.GetMaterialManager().GetMaterials();
        const uint32_t errorSlot = textures.GetErrorHandle().slotIdx;

        const uint32_t whiteSrgb = textures.GetPlaceholderSlot(Shift::ETexturePlaceholder::WhiteSRGB);
        const uint32_t whiteLinear = textures.GetPlaceholderSlot(Shift::ETexturePlaceholder::WhiteLinear);
        const uint32_t flatNormal = textures.GetPlaceholderSlot(Shift::ETexturePlaceholder::FlatNormal);

        //! Four distinct images. Collapsing any two of them puts "nothing was authored" and "the
        //! load failed" back on one answer, which is the bug this closed. The two whites carry the
        //! same bytes and differ only in FORMAT, which is exactly why they cannot be one image
        CHECK_MESSAGE(whiteSrgb != errorSlot, "the sRGB white placeholder is the error texture");
        CHECK_MESSAGE(whiteLinear != errorSlot, "the linear white placeholder is the error texture");
        CHECK_MESSAGE(flatNormal != errorSlot, "the flat-normal placeholder is the error texture");
        CHECK_MESSAGE(whiteSrgb != whiteLinear, "one image serves both the sRGB and the linear white placeholder");
        CHECK_MESSAGE(whiteSrgb != flatNormal, "the sRGB white and flat-normal placeholders share a slot");
        CHECK_MESSAGE(whiteLinear != flatNormal, "the linear white and flat-normal placeholders share a slot");

        CHECK(textures.GetFormatOfSlot(whiteSrgb) == Shift::ETextureFormat::R8G8B8A8_SRGB);
        CHECK(textures.GetFormatOfSlot(whiteLinear) == Shift::ETextureFormat::R8G8B8A8_UNORM);
        CHECK(textures.GetFormatOfSlot(flatNormal) == Shift::ETextureFormat::R8G8B8A8_UNORM);

        const bool haveModelMaterials = materials.size() > 1u;
        CHECK_MESSAGE(haveModelMaterials, "only the default material exists, so nothing to texture");
        if (!haveModelMaterials) { return; }

        //! One slot: never the failed-load marker, always its slot's colorspace, and either a 1x1
        //! placeholder (nothing authored) or a real file image with a full chain
        const auto checkSlot = [&](uint32_t slotIdx, const std::string& what,
                                   Shift::ETextureFormat expectFormat, uint32_t builtinSlot) {
            //! doctest streams the message as `builder * msg`, which binds tighter than `+` -
            //! so a concatenated message has to be a named local, like a compound condition
            const std::string notErrorTexture = what + " resolved to the error texture";
            const std::string wrongSpace = what + " was created in the wrong colorspace";
            const std::string notOnePixel = what + " placeholder is not a 1x1 image";
            const std::string noChain = what + " file image was created without a mip chain";

            CHECK_MESSAGE(slotIdx != errorSlot, notErrorTexture);

            //! AC4. A base color and an emissive are authored colors and decode through sRGB; a
            //! normal map and an ORM are numbers and must not - that was the forced-sRGB bug
            CHECK_MESSAGE(textures.GetFormatOfSlot(slotIdx) == expectFormat, wrongSpace);

            const bool isPlaceholder = slotIdx == builtinSlot;
            if (isPlaceholder) {
                CHECK_MESSAGE(textures.GetMipCountOfSlot(slotIdx) == 1u, notOnePixel);
            } else {
                //! Every material image is created with a full chain, so the 2048-square helmet
                //! maps stop aliasing at distance. Exact counts are asset-dependent and
                //! deliberately not pinned; the 1x1 above is what says the number is DERIVED
                CHECK_MESSAGE(textures.GetMipCountOfSlot(slotIdx) > 1u, noChain);
            }
        };

        //! From 0, not 1. Material 0 is the DEFAULT material, built from a bare MaterialDesc, so it
        //! is the one entry whose slot properties come from the struct's own member initializers
        //! rather than from the loader - and it is what any primitive naming no material draws
        //! with, so a generic default there is a wrong answer that reaches a real draw
        for (size_t i = 0; i < materials.size(); ++i) {
            const Shift::GPU::MaterialData& material = materials[i];
            const std::string tag = "material " + std::to_string(i) + "'s ";

            checkSlot(material.baseColorTex, tag + "base color", Shift::ETextureFormat::R8G8B8A8_SRGB, whiteSrgb);
            checkSlot(material.normalTex, tag + "normal map", Shift::ETextureFormat::R8G8B8A8_UNORM, flatNormal);
            checkSlot(material.ormTex, tag + "ORM", Shift::ETextureFormat::R8G8B8A8_UNORM, whiteLinear);
            checkSlot(material.emissiveTex, tag + "emissive", Shift::ETextureFormat::R8G8B8A8_SRGB, whiteSrgb);
            checkSlot(material.occlusionTex, tag + "occlusion", Shift::ETextureFormat::R8G8B8A8_UNORM, whiteLinear);
        }

        //! The packed-ORM dedup check that stood here was deleted at it
        //! looped over EVERY material asserting occlusion and metallic-roughness share one slot,
        //! which holds only for the two committed assets that declare them as the same image

        //! The factor-only model (the sphere) declares no textures at all, so it is the entry that
        //! exercises every placeholder arm at once. Before this batch all four of its slots were the
        //! green error texture: its base color multiplied to green, its ORM read occlusion 0, and
        //! its absent normal map tilted every surface.
        //! Deliberately skips material 0, which satisfies this trivially - the point is to prove
        //! the factor-only MODEL reached the scene, not that a default material exists
        bool sawFactorOnlyMaterial = false;
        for (size_t i = 1; i < materials.size(); ++i) {
            const Shift::GPU::MaterialData& material = materials[i];
            const bool allDefault = material.baseColorTex == whiteSrgb
                                 && material.normalTex == flatNormal
                                 && material.ormTex == whiteLinear
                                 && material.emissiveTex == whiteSrgb
                                 && material.occlusionTex == whiteLinear;
            if (allDefault) { sawFactorOnlyMaterial = true; }
        }
        CHECK_MESSAGE(sawFactorOnlyMaterial,
                      "no material resolved every slot to its placeholder - the factor-only model is "
                      "missing from the scene, or its unset slots still land on the error texture");

        //! ...and a 1x1 image has exactly one level, which is what says the count came from the
        //! dimensions rather than from a constant
        CHECK_MESSAGE(textures.GetMipCount(textures.GetErrorHandle()) == 1u,
                      "the 1x1 error texture was given more than one mip level");

        //! The cache is what stops one shared image being decoded and uploaded once per reference.
        //! Nothing was cached at all if this is zero, and the placeholders are deliberately not in it
        CHECK_MESSAGE(textures.GetLoadedCount() > 0u,
                      "the texture cache holds nothing, so every reference re-loaded its file");
    }
}

TEST_SUITE("EngineSmoke [app]") {

//! One linear case on purpose: engine boot is expensive and the phases build on each other
//! (doctest SUBCASEs would re-boot the engine per subcase)
TEST_CASE("the engine survives a scripted frame storm validation-clean") {
    //! Isolate the process-global validation counters from anything that ran before us
    Shift::ResetValidationStats();

    //! The backend's standard feature set, plus sync-validation
    Shift::RHIRequiredFeatures features = Shift::ShiftSelectedAPI::requiredFeatures;
    features.VK_syncValidation = true;

    Shift::EngineDescriptor desc;
    desc.width = 1080;
    desc.height = 720;
    desc.windowName = "ShiftSmokeTest";
    desc.windowVisible = false;
    desc.featuresOverride = features;

    Shift::ShiftEngine engine;
    REQUIRE_MESSAGE(engine.Init(desc), "engine failed to initialize ([app] tests need a GPU/driver)");

    //! Ssample the resolved GPU zones every frame and keep the max 'Frame' duration.
    //! A hidden-window frame may record no passes (Frame span ~0), so we can't trust whichever
    //! frame is collected last -- but frame 0 forces a viewport pass, so a working timestamp
    //! pipeline must yield at least one positive sample somewhere across the run.
    float maxFrameMs = 0.0f;
    bool sawFrameZone = false;
    Shift::DebugLabelColor frameColor{};
    //! How many frames actually recorded a scene pass. The depth attachment and the draws only
    //! exist inside it, so this is what says whether the run exercised them at all - and whether it
    //! exercised them on OVERLAPPING frames, which is the only way a cross-frame depth hazard could
    //! show up in sync validation
    uint32_t viewportPassFrames = 0;

    auto tick = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            REQUIRE(engine.Tick(FIXED_DT));
            for (const Shift::GPUTimeRange& range : engine.GetRenderer().GetLastFrameGPUTimeRanges()) {
                if (range.name == "Frame") {
                    sawFrameZone = true;
                    maxFrameMs = std::max(maxFrameMs, range.milliseconds);
                    frameColor = range.color;
                }
                if (range.name == "ViewportPass") {
                    ++viewportPassFrames;
                }
            }
        }
    };

    GLFWwindow* windowHandle = engine.GetWindow().GetHandle();

    //! Phase 1: steady warmup
    tick(30);

    //! The scene renders into an HDR target and the tonemap pass writes the display target.
    //! Both pipelines on fallback shaders would still run validation-clean, so ask directly
    {
        auto& pipelines = engine.GetRenderer().GetPipelineManager();
        //! Every raster flag combination, not just the one the boot scene draws with: an
        //! alpha-masked variant nobody instantiates is a Slang generic that never gets lowered,
        //! so this is the only thing that compiles the masked specialization until Sponza arrives
        for (uint32_t flagIdx = 0; flagIdx < Shift::Graphics::MATERIAL_RASTER_COMBINATIONS; ++flagIdx) {
            CAPTURE(flagIdx);
            const auto rasterFlags = static_cast<Shift::Graphics::EMaterialRasterFlags>(flagIdx);
            CHECK_MESSAGE(!pipelines.IsRunningFallback(engine.GetRenderer().GetForwardPipeline(rasterFlags)),
                          "a forward raster flag combination is running on fallback shaders");
            //! Same reasoning for the debug table: ShadeDebug<AlphaMasked> and DebugShade are only
            //! lowered to SPIR-V because something instantiates them, and nothing else does
            CHECK_MESSAGE(!pipelines.IsRunningFallback(engine.GetRenderer().GetForwardDebugPipeline(rasterFlags)),
                          "a forward DEBUG raster flag combination is running on fallback shaders");
        }
        CHECK_MESSAGE(!pipelines.IsRunningFallback(engine.GetRenderer().GetPostProcessSystem().GetToneMapSystem().GetPipeline()),
                      "the tonemap pipeline is running on fallback shaders");
        //! The box pass draws nothing until something is selected and samples nothing when it does, so
        //! a fallback substitution here is invisible to validation AND to the hot-reload row below
        CHECK_MESSAGE(!pipelines.IsRunningFallback(engine.GetRenderer().GetSelectionBoxSystem().GetPipeline()),
                      "the selection box pipeline is running on fallback shaders");
        //! Same blindness: the icon pass samples nothing, so a fallback here is invisible to validation
        CHECK_MESSAGE(!pipelines.IsRunningFallback(engine.GetRenderer().GetLightIconSystem().GetPipeline()),
                      "the light icon pipeline is running on fallback shaders");
        //! a fallback compute entry writes nothing, so a broken pass is a frozen exposure and
        //! nothing else - invisible to validation and to the picture
        auto& autoExposure = engine.GetRenderer().GetPostProcessSystem().GetAutoExposureSystem();
        CHECK_MESSAGE(!pipelines.IsRunningFallback(autoExposure.GetBuildPipeline()),
                      "the auto-exposure build pipeline is running on the fallback compute shader");
        CHECK_MESSAGE(!pipelines.IsRunningFallback(autoExposure.GetReducePipeline()),
                      "the auto-exposure reduce pipeline is running on the fallback compute shader");

        auto& textures = engine.GetRenderer().GetTextureManager();
        CHECK_MESSAGE(textures.GetFormat(engine.GetRenderer().GetViewportHDR()) == Shift::ETextureFormat::R16G16B16A16_SFLOAT,
                      "the scene is not rendering into an RGBA16F target");
    }

    //! Read the rendered image back and look for shading math that went bad - a NaN or
    //! an overflow is invisible on screen, invisible to every validation layer, and RGBA16F is the
    //! ONLY surface in this engine that could hold one (an 8-bit target is normalized fixed point).
    //! Two things this deliberately does NOT claim. (1) That anything was DRAWN: the scene pass
    //! clears to 0.1 grey, so a run where every draw failed still reads back clean here - AC3's
    //! 'non-black' half was dropped at the commit-4 gate rather than quietly satisfied by a clear
    //! colour. (2) That a NaN would be caught: no injection reproducibly put one in the target on
    //! this hardware, so the isfinite check below is UNDEMONSTRATED. The saturation check is the
    //! demonstrated one - see the LARGEST_HALF comment
    {
        auto& capture = engine.GetRenderer().GetCaptureSystem();
        const Shift::Graphics::CapturedImage hdr = capture.Capture(
                engine.GetRenderer().GetCaptureTarget(Shift::Graphics::EViewportTarget::SceneHDR));
        REQUIRE_MESSAGE(hdr.IsValid(), "the HDR scene target did not read back at all");
        CHECK_MESSAGE(hdr.format == Shift::ETextureFormat::R16G16B16A16_SFLOAT,
                      "the capture came back in a format that cannot represent a NaN");

        //! The largest finite half, and the reason there are TWO checks here rather than one.
        //! Measured on this machine, reproduced twice: a shader adding 1e30 to every drawn pixel
        //! leaves 159960 components pinned at this value and ZERO non-finite ones - the
        //! float32->float16 attachment write CLAMPS instead of yielding an Inf. So the isfinite
        //! scan does not see an overflow at all; the saturation count is what catches it.
        //! Headroom, also measured: the clean boot scene peaks at 221.4, ~300x below this, so a
        //! component sitting exactly on the format's limit is pathological rather than bright
        constexpr float LARGEST_HALF = 65504.0f;

        const size_t halfCount = hdr.pixels.size() / sizeof(uint16_t);
        size_t nonFinite = 0;
        size_t saturated = 0;
        for (size_t i = 0; i < halfCount; ++i) {
            uint16_t raw = 0;
            std::memcpy(&raw, hdr.pixels.data() + i * sizeof(uint16_t), sizeof(uint16_t));
            const float value = glm::unpackHalf1x16(raw);
            if (!std::isfinite(value)) { ++nonFinite; }
            else if (std::fabs(value) >= LARGEST_HALF) { ++saturated; }
        }

        const std::string nanMessage =
            "the HDR scene target holds " + std::to_string(nonFinite) + " non-finite components out of " +
            std::to_string(halfCount) + " - the shading math produced a NaN or an Inf";
        CHECK_MESSAGE(nonFinite == 0u, nanMessage);

        const std::string saturationMessage =
            "the HDR scene target holds " + std::to_string(saturated) + " components pinned at the "
            "largest representable half - either the shading overflowed RGBA16F, or a NaN was "
            "clamped to it on the way in";
        CHECK_MESSAGE(saturated == 0u, saturationMessage);

        //! The screenshot path end to end, on the DISPLAY target rather than the HDR one: a PNG
        //! of an RGBA16F capture would need a tonemap the writer refuses to invent
        const std::string shotPath = "Shift_SmokeCapture.png";
        //! Delete first, or a file left by an earlier green run makes the on-disk check below pass
        //! even when this run wrote nothing - which is exactly what the check exists to catch
        std::error_code removeError;
        std::filesystem::remove(shotPath, removeError);

        const bool shotWritten = capture.CaptureAndWritePNG(
                engine.GetRenderer().GetCaptureTarget(Shift::Graphics::EViewportTarget::DisplayColor), shotPath);
        CHECK_MESSAGE(shotWritten,
                      "the screenshot path failed to capture the display target or write a PNG");

        std::ifstream shotFile(shotPath, std::ios::binary | std::ios::ate);
        const bool shotLanded = shotFile.is_open() && shotFile.tellg() > 0;
        CHECK_MESSAGE(shotLanded, "no non-empty PNG landed on disk, so the writer only claimed to work");
    }

    //! Phase 1.4: the debug views and the light icon overlay must each CHANGE the picture.
    //! Both are invisible to validation - a debug pipeline that never got bound, or an overlay pass
    //! that drew nothing, renders a perfectly legal frame - so the display target is the only
    //! witness. The restore at the end is also a determinism check: same scene, same camera, same
    //! fixed dt, so the lit image must come back byte for byte (P4.5 5.2)
    {
        auto& capture = engine.GetRenderer().GetCaptureSystem();
        auto& settings = engine.GetRenderer().GetSettings();

        const auto displayPixels = [&]() {
            const Shift::Graphics::CapturedImage shot = capture.Capture(
                    engine.GetRenderer().GetCaptureTarget(Shift::Graphics::EViewportTarget::DisplayColor));
            REQUIRE_MESSAGE(shot.IsValid(), "the display target did not read back");
            return shot.pixels;
        };

        //! Manual exposure for this phase: auto-exposure adapts every frame, so the lit image is not
        //! byte-stable across ticks, which is what the restore checks below compare
        settings.autoExposureEnabled = false;
        tick(2);
        const auto lit = displayPixels();

        settings.debugViewMode = Shift::GPU::EDebugViewMode::Albedo;
        tick(2);
        const auto albedo = displayPixels();
        CHECK_MESSAGE(albedo != lit,
                      "the albedo debug view renders the lit image, so the debug pipeline table is never bound");

        settings.debugViewMode = Shift::GPU::EDebugViewMode::Normal;
        tick(2);
        CHECK_MESSAGE(displayPixels() != albedo,
                      "two debug views produce the same image, so debugViewMode is not reaching the shader");

        //! Restore the view FIRST and on its own: changing the mode and the icon toggle in one step
        //! would let a broken debug->lit restore be reported as a broken icon pass
        settings.debugViewMode = Shift::GPU::EDebugViewMode::Lit;
        tick(2);
        const auto litAgain = displayPixels();
        CHECK_MESSAGE(litAgain == lit,
                      "the lit image did not come back after the debug views, so a debug mode left state behind");

        settings.showLightIcons = false;
        tick(2);
        CHECK_MESSAGE(displayPixels() != litAgain,
                      "turning the light icons off changed nothing, so the overlay never drew");

        settings.showLightIcons = true;
        tick(2);
        CHECK_MESSAGE(displayPixels() == lit,
                      "the lit image did not come back once the icons were restored");

        settings.autoExposureEnabled = true;
        tick(2);
    }

    //! the auto-exposure passes demonstrably ran. Nothing consumes the exposure yet, so
    //! the picture cannot tell a working pass from a dead one - only a readback can (spec AC4; AC8 dropped, see the zero-on-consume check)
    {
        auto& capture = engine.GetRenderer().GetCaptureSystem();
        auto& autoExposure = engine.GetRenderer().GetPostProcessSystem().GetAutoExposureSystem();
        const auto& settings = engine.GetRenderer().GetSettings();

        //! the reduce wrote a real value - finite, inside the clamp, and moved off the boot seed
        const std::vector<uint8_t> exposureBytes = capture.CaptureBuffer(autoExposure.GetExposureCaptureTarget());
        REQUIRE_MESSAGE(exposureBytes.size() == sizeof(float), "the exposure buffer did not read back");
        float exposure = 0.0f;
        std::memcpy(&exposure, exposureBytes.data(), sizeof(float));
        CAPTURE(exposure);

        CHECK_MESSAGE(std::isfinite(exposure), "the adapted exposure is not finite, and NaN never leaves the filter");
        const float exposureEV = std::log2(exposure);
        CAPTURE(exposureEV);
        //! Slack for the float round trip through log2
        const bool aboveMin = exposureEV >= settings.autoExposureMinEV - 1e-3f;
        const bool belowMax = exposureEV <= settings.autoExposureMaxEV + 1e-3f;
        CHECK_MESSAGE(aboveMin, "the adapted exposure is below the configured EV window");
        CHECK_MESSAGE(belowMax, "the adapted exposure is above the configured EV window");
        CHECK_MESSAGE(exposure != std::exp2(Shift::Graphics::RendererSettings::DEFAULT_EXPOSURE),
                      "the exposure still holds its boot seed, so the reduce pass never wrote it");

        //! Zero-on-consume: after a whole lit frame the reduce has cleared every bin, so a non-zero
        //! bin means it skipped the clear and the next frame tallies on top of this one. The exact
        //! per-frame tally (sum == pixel count) is NOT checked: nothing survives the frame to read
        const std::vector<uint8_t> histogramBytes = capture.CaptureBuffer(autoExposure.GetHistogramCaptureTarget());
        REQUIRE_MESSAGE(histogramBytes.size() == Shift::GPU::AUTO_EXPOSURE_HISTOGRAM_BINS * sizeof(uint32_t),
                        "the histogram did not read back");
        std::vector<uint32_t> bins(Shift::GPU::AUTO_EXPOSURE_HISTOGRAM_BINS);
        std::memcpy(bins.data(), histogramBytes.data(), histogramBytes.size());
        uint64_t leftover = 0;
        for (const uint32_t count : bins) { leftover += count; }
        CAPTURE(leftover);
        CHECK_MESSAGE(leftover == 0u, "the histogram survived the frame: the reduce pass did not zero it on consume");
    }

    //! Phase 1.5: the global sampler array is a cache, not a fixed table.
    //! Boot already registered the states shader code names by constant; what matters here is that
    //! the array behaves like a cache on both sides - identical states share a slot, and a state
    //! nobody thought of at startup can still be had
    {
        auto& samplers = engine.GetRenderer().GetSamplerManager();

        const uint32_t namedCount = samplers.GetCount();
        CHECK_MESSAGE(namedCount == 4u,
                      "boot did not end with exactly the four named samplers; either one failed to "
                      "create or something registered a duplicate state");
        CHECK_MESSAGE(samplers.Get(Shift::GPU::SAMPLER_ANISO_REPEAT) != nullptr,
                      "the slot a shader would index with SAMPLER_ANISO_REPEAT holds no sampler");

        //! The viewport sampler already exercised this at boot: it asks for nearest/repeat under a
        //! different debug name and must land on the named slot rather than spend a fifth one
        Shift::SamplerDescriptor repeated{};
        repeated.minFilter = Shift::EFilterMode::Nearest;
        repeated.magFilter = Shift::EFilterMode::Nearest;
        repeated.name = "ADifferentDebugName";
        const uint32_t deduped = samplers.GetOrCreate(repeated);
        CHECK_MESSAGE(deduped == Shift::GPU::SAMPLER_NEAREST_REPEAT,
                      "an identical sampler state took a second slot - the debug name is splitting the cache");
        CHECK(samplers.GetCount() == namedCount);

        //! ...and a state nobody registered at boot is reachable mid-run, which is why b0 is
        //! update-after-bind: frames have already run by now, so this writes a descriptor into a
        //! set that in-flight command buffers have genuinely bound
        Shift::SamplerDescriptor nearestClamp{};
        nearestClamp.minFilter = Shift::EFilterMode::Nearest;
        nearestClamp.magFilter = Shift::EFilterMode::Nearest;
        nearestClamp.addressModeU = Shift::ESamplerAddressMode::ClampEdge;
        nearestClamp.addressModeV = Shift::ESamplerAddressMode::ClampEdge;
        nearestClamp.addressModeW = Shift::ESamplerAddressMode::ClampEdge;
        nearestClamp.name = "NearestClamp";
        const uint32_t fresh = samplers.GetOrCreate(nearestClamp);
        CHECK_MESSAGE(fresh == namedCount, "a new sampler state did not take the next free slot");
        CHECK(samplers.Get(fresh) != nullptr);
        CHECK(samplers.GetCount() == namedCount + 1u);
    }
    tick(3);

    //! Phase 2: OS-window resize
    //! Exercises OUT_OF_DATE/SUBOPTIMAL acquires, swapchain + per-image semaphore recreation,
    //! and the abandoned-frame path (acquire fails, frame skipped, no submit)
    const std::pair<int, int> windowSizes[] = {
        {640, 480}, {333, 777}, {1280, 800}, {200, 150}, {1080, 720},
    };
    for (const auto& [width, height] : windowSizes) {
        glfwSetWindowSize(windowHandle, width, height);
        tick(3);
    }
    //! Burst: several resizes coalesced into one frame's event poll
    glfwSetWindowSize(windowHandle, 500, 500);
    glfwSetWindowSize(windowHandle, 600, 400);
    glfwSetWindowSize(windowHandle, 1080, 720);
    tick(3);

    //! Phase 3: iconify/restore (0-size frames: present is skipped, viewport still renders)
    glfwIconifyWindow(windowHandle);
    tick(1);
    //! Minimized client size is OS policy, not ours: report (without failing) if the
    //! skip-present path did not actually engage on this platform
    const bool iconifiedToZeroSize =
            engine.GetWindow().GetWidth() == 0 || engine.GetWindow().GetHeight() == 0;
    WARN_MESSAGE(iconifiedToZeroSize,
                 "iconify did not yield a 0-sized framebuffer; the skip-present path went unexercised");
    tick(4);
    glfwRestoreWindow(windowHandle);
    tick(1);
    //! Win32 restore can force a hidden window visible; re-hide to keep the run windowless
    glfwHideWindow(windowHandle);
    tick(4);

    //! Phase 4: viewport render-target resize storm
    //! Every resize recreates the RT, re-registers the ImGui descriptor and defers the old
    //! texture's delete to the next frame: 30 in a row is a deferred-destruction soak
    auto& renderer = engine.GetRenderer();
    //! Each resize also gives the HDR target a new bindless slot and releases the old one later
    const uint32_t liveTexturesBeforeStorm = renderer.GetTextureManager().GetLiveCount();
    for (int i = 0; i < 30; ++i) {
        const uint32_t width = 160 + static_cast<uint32_t>((i * 97) % 800);
        const uint32_t height = 120 + static_cast<uint32_t>((i * 61) % 600);
        renderer.ResizeViewport(width, height);
        tick(1);
    }
    renderer.ResizeViewport(0, 0);      //! Guard path: must be a harmless no-op
    renderer.ResizeViewport(1, 1);      //! Smallest valid render target
    tick(2);
    renderer.ResizeViewport(1, 1);      //! Same-size early-out path
    tick(2);

    renderer.ResizeViewport(800, 400);
    tick(3);

    CHECK_MESSAGE(renderer.GetTextureManager().GetLiveCount() == liveTexturesBeforeStorm,
                  "the resize storm left extra live texture slots: old HDR targets are not being released");

    const Shift::GPU::FrameConstants* wideFrame = renderer.GetFrameConstants(0);
    REQUIRE_MESSAGE(wideFrame != nullptr, "frame slot 0 has no frame constants");
    const float wideProjX = wideFrame->proj[0][0];

    for (uint32_t slot = 0; slot < Shift::Conf::SHIFT_MAX_FRAMES_IN_FLIGHT; ++slot) {
        CAPTURE(slot);
        const Shift::GPU::FrameConstants* frame = renderer.GetFrameConstants(slot);
        REQUIRE_MESSAGE(frame != nullptr, "in-flight slot has no frame constants");

        //! Several frames have gone by, so every slot must have been written. A slot still holding
        //! the zeroed initial state means the renderer writes one slot for every frame instead of
        //! the frame's own - which would be invisible on screen and a race under overlap
        const bool viewProjWritten = MaxAbs(frame->viewProj) > 0.0f;
        CHECK_MESSAGE(viewProjWritten,
                      "frame slot was never written: the ring is not being indexed per frame");

        //! The shader multiplies by viewProj alone, so it has to agree with the view and proj it
        //! was built from - this is what catches a half-updated or torn write
        CHECK(MaxAbsDiff(frame->viewProj, frame->proj * frame->view) < 1e-4f);

        //! The pull-model stream addresses reached the struct the shader reads. Zero here means the
        //! vertex shader is dereferencing a null pointer for every vertex
        CHECK_MESSAGE(frame->positionsRef != 0, "position stream address never reached the GPU struct");
        CHECK_MESSAGE(frame->normalsRef != 0, "normal stream address never reached the GPU struct");
        CHECK_MESSAGE(frame->tangentsRef != 0, "tangent stream address never reached the GPU struct");
        CHECK_MESSAGE(frame->uvsRef != 0, "uv stream address never reached the GPU struct");

        //! Four SEPARATE merged buffers. One address repeated would mean two streams were created
        //! from the same handle, and every normal would read as a position
        //! All SIX pairs, not a cycle of four: positions aliasing tangents is just as wrong as
        //! positions aliasing normals, and a chain of neighbour comparisons misses it
        std::vector<uint64_t> streamRefs{
            frame->positionsRef, frame->normalsRef, frame->tangentsRef, frame->uvsRef
        };
        std::sort(streamRefs.begin(), streamRefs.end());
        const bool streamsDistinct = std::unique(streamRefs.begin(), streamRefs.end()) == streamRefs.end();
        CHECK_MESSAGE(streamsDistinct, "two SoA vertex streams resolve to the same address");

        //! Each frame in flight hands the shader ITS OWN ObjectData slot - that is the whole reason
        //! the array is a per-frame ring rather than one shared buffer
        CHECK_MESSAGE(frame->objectBufferRef != 0, "object array address never reached the GPU struct");
        CHECK_MESSAGE(frame->submeshInstanceBufferRef != 0,
                      "submesh instance list address never reached the GPU struct");
    }

    {
        const Shift::GPU::FrameConstants* slot0 = renderer.GetFrameConstants(0);
        const Shift::GPU::FrameConstants* slot1 = renderer.GetFrameConstants(1);
        REQUIRE(slot0 != nullptr);
        REQUIRE(slot1 != nullptr);
        CHECK_MESSAGE(slot0->objectBufferRef != slot1->objectBufferRef,
                      "two frames in flight were handed the SAME ObjectData address, so one frame's "
                      "CPU rewrite lands in an array the other is still reading");
        CHECK_MESSAGE(slot0->submeshInstanceBufferRef != slot1->submeshInstanceBufferRef,
                      "two frames in flight were handed the SAME submesh instance list address");
    }

    //! The merged scene geometry, the extracted frame, and the one number the pull model
    //! cannot work without. Keyed on the committed asset only: DamagedHelmet is downloaded (R7)
    CheckExtractedFrame(renderer, engine.GetScene());
    CheckMaterials(renderer);
    CheckMaterialTextures(renderer);

    //! The editor's material write path, end to end. The pointer is re-fetched rather than held
    //! across a tick - nothing registers a material mid-run today, but the array reallocates the
    //! day something does. The flag half is what could not be checked before: slice 3a proved the
    //! masked module CONTAINS the discard, this is the first time a draw is recorded with it
    {
        const std::vector<Shift::Graphics::DrawItem>& drawn = renderer.GetRenderScene().GetDrawItems();
        REQUIRE_MESSAGE(!drawn.empty(), "no draws were extracted, so the material edit has no subject");

        const uint32_t edited = drawn.front().materialIndex;
        Shift::Graphics::MaterialManager& materials = renderer.GetMaterialManager();
        Shift::GPU::MaterialData* edit = materials.EditMaterial(edited);
        REQUIRE_MESSAGE(edit != nullptr, "a draw named a material the manager does not have");

        const Shift::GPU::MaterialData before = *edit;
        const Shift::Graphics::EMaterialRasterFlags flagsBefore = materials.GetRasterFlags(edited);
        constexpr float EDITED_ROUGHNESS = 0.125f;

        edit->roughnessFactor = EDITED_ROUGHNESS;
        materials.SetRasterFlags(edited, flagsBefore | Shift::Graphics::EMaterialRasterFlags::Masked);
        tick(2);

        const Shift::GPU::MaterialData* ring = renderer.GetMaterialData(0);
        REQUIRE_MESSAGE(ring != nullptr, "material ring slot 0 does not resolve");
        CHECK_MESSAGE(ring[edited].roughnessFactor == EDITED_ROUGHNESS,
                      "a material edit never reached the frame ring, so the editor is writing a copy");

        bool drawnMasked = false;
        for (const Shift::Graphics::DrawItem& item : renderer.GetRenderScene().GetDrawItems()) {
            if (item.materialIndex != edited) { continue; }
            drawnMasked = drawnMasked
                       || Shift::Graphics::Any(item.rasterFlags & Shift::Graphics::EMaterialRasterFlags::Masked);
        }
        CHECK_MESSAGE(drawnMasked, "a material's raster flags changed but its draws kept the old "
                                   "variant, so extraction is not re-reading them");

        Shift::GPU::MaterialData* restore = materials.EditMaterial(edited);
        REQUIRE_MESSAGE(restore != nullptr, "the edited material went missing mid-test");
        *restore = before;
        materials.SetRasterFlags(edited, flagsBefore);
        tick(2);
    }

    //! The Materials panel's "Selection only" filter, checked a DIFFERENT way than it computes:
    //! the union over every root must equal the flat set over every mesh node. A descent that
    //! stopped at the root, or walked up instead of down, cannot satisfy that
    {
        const Shift::ShiftScene& shiftScene = engine.GetScene();

        std::vector<uint32_t> fromRoots;
        for (const Shift::NodeID root : shiftScene.GetRoots()) {
            const std::vector<uint32_t> used = Shift::Editor::CollectSubtreeMaterials(shiftScene, root);
            fromRoots.insert(fromRoots.end(), used.begin(), used.end());
        }
        std::sort(fromRoots.begin(), fromRoots.end());
        fromRoots.erase(std::unique(fromRoots.begin(), fromRoots.end()), fromRoots.end());

        std::vector<uint32_t> fromNodes;
        const auto meshView = shiftScene.GetRegistry().view<const Shift::MeshProperty>();
        for (const auto node : meshView) {
            const std::vector<uint32_t>& assigned = meshView.get<const Shift::MeshProperty>(node).materials;
            fromNodes.insert(fromNodes.end(), assigned.begin(), assigned.end());
        }
        std::sort(fromNodes.begin(), fromNodes.end());
        fromNodes.erase(std::unique(fromNodes.begin(), fromNodes.end()), fromNodes.end());

        CHECK_MESSAGE(fromRoots == fromNodes,
                      "descending the roots does not reach every mesh node's materials, so the "
                      "Materials panel's selection filter would hide some of them");
        CHECK_MESSAGE(Shift::Editor::CollectSubtreeMaterials(shiftScene, Shift::NULL_NODE).empty(),
                      "the selection filter invented materials for an invalid node");
    }

    //! the selection highlight. Walked over EVERY root rather than a chosen one,
    //! which also covers the outer skull copies that leave this 2:1 view entirely (slice 2 measured
    //! 8 culled instances here) - a box must not depend on visibility, and it cannot, because the
    //! extractor never sees culling. Moving it back inside RenderScene::Extract would break this
    {
        Shift::Editor::EditorContext& editorContext = engine.GetEditor().GetContext();

        editorContext.selectedNode = Shift::NULL_NODE;
        tick(2);
        CHECK_MESSAGE(renderer.GetSelectionBoxSystem().GetBoxes().empty(),
                      "nothing is selected but a selection box was still extracted");

        {
            const Shift::ShiftScene& pickScene = engine.GetScene();
            auto& pickMeshes = renderer.GetMeshManager();
            const glm::vec3 eye{6.5f, 1.5f, -0.5f};
            for (const Shift::NodeID pickRoot : pickScene.GetRoots()) {
                const std::optional<Shift::Graphics::WorldAABB> aim =
                    Shift::Graphics::SubtreeWorldAABB(pickScene, pickMeshes, pickRoot);
                if (!aim.has_value()) { continue; }
                const glm::vec3 target = (aim->min + aim->max) * 0.5f;
                const float aimDistance = glm::length(target - eye);
                if (aimDistance < 0.001f) { continue; }

                const Shift::Graphics::Ray pickRay{eye, glm::normalize(target - eye)};
                const Shift::NodeID hitNode = Shift::Graphics::PickNode(pickScene, pickMeshes, pickRay);
                const std::optional<Shift::Graphics::WorldAABB> hitBox =
                    Shift::Graphics::SubtreeWorldAABB(pickScene, pickMeshes, hitNode);

                const bool differentRoot = hitNode != pickRoot;
                const bool swallowsMin = hitBox.has_value() ? glm::all(glm::lessThanEqual(hitBox->min, aim->min)) : false;
                const bool swallowsMax = hitBox.has_value() ? glm::all(glm::greaterThanEqual(hitBox->max, aim->max)) : false;
                const bool swallowsAim = differentRoot ? (swallowsMin ? swallowsMax : false) : false;

                const std::string pickMessage =
                    "a ray from the boot camera at the centre of '" + std::string(pickScene.GetName(pickRoot)) +
                    "' picked '" + std::string(pickScene.GetName(hitNode)) + "', whose box ENCLOSES the aimed one - "
                    "a loose submesh box is mostly air, so its entry distance beats whatever stands inside it";
                CHECK_MESSAGE(!swallowsAim, pickMessage);
            }
        }

        const std::span<const Shift::NodeID> roots = engine.GetScene().GetRoots();
        REQUIRE_MESSAGE(!roots.empty(), "the boot scene has no roots, so selection went untested");
        for (const Shift::NodeID root : roots) {
            CAPTURE(static_cast<uint32_t>(root));
            editorContext.selectedNode = root;
            tick(2);
            CheckSelectionBoxes(renderer, engine.GetScene(), root);
        }

        //! Leave nothing selected so the phases below see the scene they expect
        editorContext.selectedNode = Shift::NULL_NODE;
        tick(2);
    }

    //! Culling at the 2:1 viewport, for the comparison after the aspect flips below
    const uint32_t culledWide = renderer.GetRenderScene().GetStats().culled;

    //! Projection tracks the VIEWPORT render target's aspect, not the OS window's: the scene is
    //! drawn into the viewport texture, and the editor is free to give it any shape
    renderer.ResizeViewport(400, 800);
    tick(3);

    const Shift::GPU::FrameConstants* tallFrame = renderer.GetFrameConstants(0);
    REQUIRE_MESSAGE(tallFrame != nullptr, "frame slot 0 has no frame constants");
    CHECK_MESSAGE(std::fabs(tallFrame->proj[0][0] - wideProjX) > 1e-3f,
                  "projection did not change when the viewport aspect flipped from 2:1 to 1:2, so "
                  "either the camera is not tracking the render target or the ring is stale");

    //! The fov is VERTICAL, so 2:1 -> 1:2 narrows the horizontal half-angle (~59 deg to
    //! ~23 deg) while leaving the vertical one alone: strictly less of the skull row at z = -8 is
    //! in view, so strictly more of it must be rejected. Two counts off ONE scene differing only in
    //! aspect, rather than a bare "culled > 0" that boundary luck could satisfy or break
    const uint32_t culledTall = renderer.GetRenderScene().GetStats().culled;
    CHECK_MESSAGE(culledTall > culledWide,
                  "narrowing the viewport's horizontal field of view did not cull more submesh "
                  "instances, so the cull is not reading the frame's frustum");

    {
        const Shift::GPU::FrameConstants* before = renderer.GetFrameConstants(0);
        REQUIRE(before != nullptr);
        const glm::mat4 viewBefore = before->view;

        //! Exactly what MouseButtonCallback/KeyCallback do when you hold RMB and press W
        Shift::inp::Keyboard::GetInstance().SetKeyAction(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS);
        Shift::inp::Keyboard::GetInstance().SetKeyAction(GLFW_KEY_W, GLFW_PRESS);
        tick(5);
        Shift::inp::Keyboard::GetInstance().SetKeyAction(GLFW_KEY_W, GLFW_RELEASE);
        Shift::inp::Keyboard::GetInstance().SetKeyAction(GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE);
        tick(2);

        const Shift::GPU::FrameConstants* after = renderer.GetFrameConstants(0);
        REQUIRE(after != nullptr);
        CHECK_MESSAGE(MaxAbsDiff(viewBefore, after->view) > 1e-4f,
                      "holding RMB + W did not move the camera: either the controller never ran, "
                      "or the camera's movement never reached the frame constants");
    }

    //! Phase 5: shader hot-reload (watcher deliberately bypassed: MarkDirty is used)
    //! Real recompile, in-place pipeline rebuild, retired GPU handle released via the deferred
    //! executor once the timeline passes. Each Lib module is asked SEPARATELY because a
    //! dependency list reaching one says nothing about another - every module the forward file
    //! imports has to be listed here, or an edit to it silently rebuilds nothing.
    //! The count is how many pipelines import the file. FrameData reaches every pass (forward,
    //! tonemap, the P4.4b 3b selection box, the P4.5 5.2 light icons, and both auto-exposure compute
    //! pipelines); Bindless reaches forward, tonemap and both auto-exposure pipelines - their file
    //! imports it once for the build pass, so the reduce pass rebuilds with it - since neither
    //! overlay samples anything.
    //! The forward pass is one pipeline PER RASTER FLAG COMBINATION since P4.4b slice 3, and since
    //! 5.2 every combination exists TWICE - lit and debug-view - out of the same file, so a module
    //! the forward file imports reaches 2x the combination count. Both halves are derived rather
    //! than typed: a new raster flag or a third pixel variant must not need this table edited. The
    //! counts themselves are pinned by the fallback loop above
    constexpr uint32_t FORWARD_PIPELINES = Shift::Graphics::MATERIAL_RASTER_COMBINATIONS * 2;
    struct DirtiedShader {
        const char* path;
        uint32_t expectedRebuilds;
    };
    const DirtiedShader dirtiedShaders[] = {
        {"Forward/Forward.slang", FORWARD_PIPELINES},
        {"PostProcess/Tonemap.slang", 1},
        {"Editor/SelectionBox.slang", 1},
        {"Editor/LightIcon.slang", 1},
        //! Two compute pipelines out of one file - and a rebuild that came back as a GRAPHICS
        //! pipeline would fail creation here, which is what spec R4 is about
        {"PostProcess/AutoExposure.slang", 2},
        {"Lib/FrameData.slang", FORWARD_PIPELINES + 5},
        //! Imported by FrameData, so it reaches exactly what FrameData reaches
        {"../../Source/Graphics/RHI/Shaders/BufferAccess.slang", FORWARD_PIPELINES + 5},
        {"Lib/Bindless.slang", FORWARD_PIPELINES + 3},
        {"Lib/VertexPull.slang", FORWARD_PIPELINES},
        {"Lib/MaterialFetch.slang", FORWARD_PIPELINES},
        {"Lib/BRDF.slang", FORWARD_PIPELINES},
        {"Lib/Lighting.slang", FORWARD_PIPELINES},
        {"Lib/Exposure.slang", FORWARD_PIPELINES},
        //! The 5.2 pair. SurfaceInput is imported by the lit entries too, so an edit to the shared
        //! unpack had better reach them - that reach is the whole reason the debug views can be
        //! trusted to show what shading sees
        {"Lib/SurfaceInput.slang", FORWARD_PIPELINES},
        {"Lib/DebugView.slang", FORWARD_PIPELINES},
        //! Reached THROUGH Lib.Lighting by the forward file, and directly by the icon pass
        {"Lib/LightFetch.slang", FORWARD_PIPELINES + 1},
    };
    for (const DirtiedShader& shader : dirtiedShaders) {
        CAPTURE(shader.path);
        renderer.GetShaderManager().MarkDirty(std::filesystem::path(Shift::Util::GetShiftShaderSrcDir() + shader.path).lexically_normal().string());
        CHECK_MESSAGE(renderer.HotReloadShaders() == shader.expectedRebuilds,
                      "marking this dirty rebuilt the wrong number of pipelines: a dependency "
                      "list does not reach through the import");
        tick(5);
    }

    //! Phase 5.5: a pipeline with ONE uncompilable stage must come out internally consistent -
    //! every stage falls back together, or the real PS reads varyings the fallback VS never
    //! wrote (VUID-RuntimeSpirv-OpEntryPoint-08743). That is reported at pipeline creation, so
    //! the probe never draws. The broken stage is a path that does not exist, so no fixture file
    //! is needed. Runs AFTER the hot-reload loop: it leaves a fallback asset behind that every
    //! later MarkDirty would retry
    {
        const uint64_t errorsBeforeProbe = Shift::GetValidationStats().errorCount;

        Shift::ShaderDescriptor brokenVS;
        brokenVS.type = Shift::EShaderType::Vertex;
        brokenVS.path = Shift::Util::GetShiftShaderSrcDir() + "Forward/NoSuchShader.slang";
        brokenVS.entry = "mainVS";

        Shift::ShaderDescriptor realPS;
        realPS.type = Shift::EShaderType::Fragment;
        realPS.path = Shift::Util::GetShiftShaderSrcDir() + "Forward/Forward.slang";
        realPS.entry = "mainPS";

        //! The layout comes from the descriptor, not the shaders, so it stays what a real
        //! forward pipeline declares even though the fallback uses none of it
        Shift::PipelineDescriptor probeDesc;
        probeDesc.name = "FallbackProbe";
        probeDesc.colorBlendConfig.attachments.push_back(
                {.format = Shift::Graphics::Renderer::VIEWPORT_HDR_FORMAT});
        probeDesc.pushConstants = Shift::PushConstantRange{
            .offset = 0,
            .size = static_cast<uint32_t>(sizeof(Shift::GPU::PushConstants)),
            .stageFlags = Shift::EBindingVisibility::Vertex | Shift::EBindingVisibility::Fragment
        };
        probeDesc.descriptorLayouts.resize(Shift::Graphics::GlobalResourceSet::SET_INDEX + 1);
        probeDesc.descriptorLayouts[Shift::Graphics::GlobalResourceSet::SET_INDEX] =
                Shift::Graphics::GlobalResourceSet::Layout();

        const std::array<Shift::ShaderDescriptor, 2> probeSources{brokenVS, realPS};
        auto& pipelines = renderer.GetPipelineManager();
        const Shift::Graphics::PipelineHandle probe = pipelines.CreatePipeline(probeDesc, probeSources);

        CHECK_MESSAGE(pipelines.Get(probe) != nullptr,
                      "a pipeline with one uncompilable stage produced nothing at all: the "
                      "fallback stands in for every stage, not for none of them");
        CHECK_MESSAGE(pipelines.IsRunningFallback(probe),
                      "the pipeline does not report itself as running on fallback shaders");
        CHECK_MESSAGE(Shift::GetValidationStats().errorCount == errorsBeforeProbe,
                      "creating a pipeline whose vertex stage failed produced validation errors: "
                      "the stages were not substituted together (F-FALLBACKSTAGE)");

        pipelines.DestroyPipeline(probe);
        tick(3);
    }

    //! Mid-run texture upload
    //! The point is that this runs on a warm engine rather than during boot: the copy goes out on
    //! the transfer queue between two frames, crosses to graphics as a queue-ownership
    //! release/acquire pair, and has its bindless slot written in the very frame that acquires it
    auto& textures = renderer.GetTextureManager();
    const Shift::Graphics::TextureHandle uploaded =
            textures.LoadTextureDeferred(Shift::Util::GetShiftRoot() + "Assets/Textures/ShiftIcon.jpg");
    CHECK_MESSAGE(textures.IsValid(uploaded), "mid-run texture load did not produce a live slot");
    //! Submit happens on the next frame, the acquire and the bindless write on that same frame
    tick(5);
    CHECK_MESSAGE(textures.IsValid(uploaded), "the mid-run texture did not survive its own upload");
    CHECK_MESSAGE(textures.GetMipCount(uploaded) > 1u,
                  "the mid-run texture was created without a mip chain");

    //! the cache. Asking for the SAME file in the SAME colorspace must hand back
    //! the slot already holding it rather than decoding and uploading it a second time
    const Shift::Graphics::TextureHandle sameAgain =
            textures.LoadTextureDeferred(Shift::Util::GetShiftRoot() + "Assets/Textures/ShiftIcon.jpg",
                                         Shift::ETextureColorSpace::SRGB);
    CHECK_MESSAGE(sameAgain == uploaded,
                  "a repeated (path, colorspace) load did not hit the cache - the file was decoded "
                  "and uploaded twice");

    //! ...and the colorspace is PART of the key, not a decoration on it. The same image reached
    //! through a normal-map slot must come back as a DIFFERENT texture in UNORM. Keying on path
    //! alone hands the second caller the first one's format, which is silently the wrong decode
    const Shift::Graphics::TextureHandle sameAsLinear =
            textures.LoadTextureDeferred(Shift::Util::GetShiftRoot() + "Assets/Textures/ShiftIcon.jpg",
                                         Shift::ETextureColorSpace::Linear);
    tick(3);
    CHECK_MESSAGE(sameAsLinear != uploaded,
                  "the same image in a second colorspace reused the first one's slot - the cache "
                  "key is missing the colorspace");
    CHECK_MESSAGE(textures.GetFormat(sameAsLinear) == Shift::ETextureFormat::R8G8B8A8_UNORM,
                  "a Linear-requested texture was still created sRGB");
    CHECK_MESSAGE(textures.GetFormat(uploaded) == Shift::ETextureFormat::R8G8B8A8_SRGB,
                  "an SRGB-requested texture was not created sRGB");

    //! ...and the mip count is a load ARGUMENT on the same footing as the colorspace, so it is
    //! part of the key too. Asking for the same file with mips off must hand back a DIFFERENT
    //! image with exactly one level, not the full-chain one already in the cache
    const Shift::Graphics::TextureHandle sameNoMips =
            textures.LoadTextureDeferred(Shift::Util::GetShiftRoot() + "Assets/Textures/ShiftIcon.jpg",
                                         Shift::ETextureColorSpace::SRGB, 1u);
    tick(3);
    CHECK_MESSAGE(sameNoMips != uploaded,
                  "a load asking for a different mip count reused the full-chain slot - the cache "
                  "key is missing mipLevels");
    CHECK_MESSAGE(textures.GetMipCount(sameNoMips) == 1u,
                  "an explicit one-level request still built a full chain");

    //! A file that does not exist must resolve to the placeholder: a usable, always-resident slot.
    //! Not a live slot holding nullptr (the next ForEachLive sweep would dereference it) and not
    //! an invalid handle either, since slotIdx is the bindless index a shader would go on to use
    const Shift::Graphics::TextureHandle missing =
            textures.LoadTextureDeferred(Shift::Util::GetShiftRoot() + "Assets/Textures/NoSuchTexture.png");
    CHECK_MESSAGE(textures.IsValid(missing), "a failed load handed out an unusable handle");
    CHECK_MESSAGE(missing == textures.GetErrorHandle(),
                  "a failed load did not fall back to the placeholder");

    //! Unloading the fallback must be refused: it is shared by every slot that has no image yet,
    //! so releasing it would strand those descriptors on a deleted image
    textures.UnloadTexture(missing);
    CHECK_MESSAGE(textures.IsValid(textures.GetErrorHandle()),
                  "the placeholder was unloaded out from under every slot referencing it");

    //! ...and none of that wedged the pending-upload list
    tick(3);

    //! Phase 7: late deferred callbacks land while frames keep flowing
    tick(60);

    //! Over the whole run at least one measured frame did real GPU work (frame 0
    //! forces a viewport pass), so a working timestamp pipeline must have produced a positive
    //! 'Frame' duration. Asserting on the running max (not the last frame) tolerates hidden-window
    //! frames that legitimately record no passes and read ~0.
    //! The scene pass - and with it the depth attachment, the index binding and every draw - only
    //! exists inside ViewportPass. If this only ever ran on frame 0 then the run says nothing about
    //! the draw path, and nothing about how two OVERLAPPING frames share one depth buffer
    CHECK_MESSAGE(viewportPassFrames > 1,
                  "the scene pass ran on at most one frame, so this run did not exercise drawing "
                  "or the depth attachment across frames");

    CHECK_MESSAGE(sawFrameZone, "no top-level 'Frame' GPU zone ever resolved");
    CHECK_MESSAGE(maxFrameMs > 0.0f,
                  "GPU 'Frame' zone never had a positive duration -- timestamps are not resolving");
    CHECK(maxFrameMs < 1000.0f);

    //! Check if frame debug range color has a timing color as well
    const bool frameColored = (frameColor.r > 0.0f) || (frameColor.g > 0.0f) || (frameColor.b > 0.0f) || (frameColor.a > 0.0f);
    CHECK_MESSAGE(frameColored, "timed debug-group color did not thread through to the resolved GPU range");

    engine.Cleanup();

    //! The whole run, including teardown leak checks, was clean
    //! The sink is static storage, so teardown reports arriving mid-RHI-destruction are counted
    const Shift::ValidationStats stats = Shift::GetValidationStats();
    std::string ring;
    for (const std::string& message : stats.lastMessages) {
        ring += message;
        ring += '\n';
    }
    CHECK_MESSAGE(stats.errorCount == 0, "validation reported errors; most recent messages:\n", ring);
    if (stats.warningCount > 0) {
        //! Errors-only bar for now (TESTING_PLAN open decision); warnings stay visible
        MESSAGE("validation warnings (not failing the gate yet): ", stats.warningCount, "\n", ring);
    }
}

}
