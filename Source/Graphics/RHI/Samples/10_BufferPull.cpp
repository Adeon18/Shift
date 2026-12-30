#include "Samples.hpp"

#include <array>
#include <cstddef>

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        struct Mesh {
            uint32_t indices[18];
            float positions[7][2];
            float colors[7][3];
        };

        //! PushConstants of 10_BufferPull.slang
        struct ShaderRefs {
            uint64_t indices;
            uint64_t positions;
            uint64_t colors;
        };
    }

    SampleOutput RunBufferPull(SampleContext& ctx) {
        constexpr std::array<Mesh, 1> HEXAGON{{{
            .indices = {0, 1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5, 0, 5, 6, 0, 6, 1},
            .positions = {{0.0f, 0.0f}, {0.5f, 0.0f}, {0.25f, 0.75f}, {-0.25f, 0.75f}, {-0.5f, 0.0f}, {-0.25f, -0.75f}, {0.25f, -0.75f}},
            .colors = {{1.0f, 1.0f, 1.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 1.0f}},
        }}};

        PipelineDescriptor desc;
        desc.pushConstants = PushConstantRange{.size = sizeof(ShaderRefs), .stageFlags = EBindingVisibility::Vertex};

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "10_BufferPull", desc);
        RHI::UniquePtr<Buffer> mesh = CreateFilledBuffer(ctx.rhi, EBufferType::Storage, std::as_bytes(std::span(HEXAGON)), "SampleMesh");
        if (!target->IsValid() || !pipeline.IsValid() || !mesh) {
            return {.error = "failed to create the target, pipeline or buffer"};
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        encoder->TransitionBuffer(*mesh, EPipelineStageFlags::VertexShaderBit, EAccessFlags::ShaderStorageReadBit);
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        const ShaderRefs refs{
            .indices = mesh->GetShaderRef(offsetof(Mesh, indices)),
            .positions = mesh->GetShaderRef(offsetof(Mesh, positions)),
            .colors = mesh->GetShaderRef(offsetof(Mesh, colors)),
        };
        encoder->SetPushConstants(*pipeline.pipeline, &refs, sizeof(refs));
        encoder->Draw({.vertexCount = 18});
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
