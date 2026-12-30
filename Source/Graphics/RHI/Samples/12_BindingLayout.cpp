#include "Samples.hpp"

#include <array>
#include <cstring>

#include "Harness.hpp"

namespace Shift::Samples {
    SampleOutput RunBindingLayout(SampleContext& ctx) {
        //! D3D12 constant buffer views need 256-byte offsets and sizes
        constexpr uint32_t TINT_STRIDE = 256;
        constexpr std::array<std::array<float, 4>, 4> TINTS{{
            {0.9f, 0.2f, 0.2f, 1.0f},
            {0.2f, 0.8f, 0.3f, 1.0f},
            {0.3f, 0.4f, 1.0f, 1.0f},
            {1.0f, 0.8f, 0.2f, 1.0f},
        }};
        constexpr std::array<uint8_t, 16> CYAN_CHECKER{0, 220, 220, 255, 0, 40, 60, 255, 0, 40, 60, 255, 0, 220, 220, 255};
        constexpr std::array<uint8_t, 16> PINK_STRIPES{255, 90, 180, 255, 255, 90, 180, 255, 60, 0, 40, 255, 60, 0, 40, 255};

        const PipelineLayoutDescriptor tintLayout{.bindings = {
            {.binding = 0, .type = EBindingType::UniformBuffer},
            {.binding = 1, .type = EBindingType::UniformBuffer},
        }};
        const PipelineLayoutDescriptor textureLayout{.bindings = {
            {.binding = 0, .type = EBindingType::SampledImage, .count = 2},
            {.binding = 2, .type = EBindingType::Sampler, .count = 2},
            {.binding = 4, .type = EBindingType::UniformBuffer},
        }};
        PipelineDescriptor desc;
        desc.descriptorLayouts = {tintLayout, textureLayout};
        desc.pushConstants = PushConstantRange{.size = sizeof(uint32_t), .stageFlags = EBindingVisibility::Vertex};

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "12_BindingLayout", desc);
        RHI::UniquePtr<Buffer> tints{ctx.rhi.CreateInterface()->CreateBuffer({.size = TINT_STRIDE * TINTS.size(), .name = "SampleTints", .type = EBufferType::Uniform})};
        RHI::UniquePtr<Texture> checker = CreateFilledTexture(ctx.rhi, 2, 2, CYAN_CHECKER, "SampleChecker");
        RHI::UniquePtr<Texture> stripes = CreateFilledTexture(ctx.rhi, 2, 2, PINK_STRIPES, "SampleStripes");
        RHI::UniquePtr<Sampler> nearest{ctx.rhi.CreateInterface()->CreateSampler({.name = "SampleNearest"})};
        RHI::UniquePtr<Sampler> linear{ctx.rhi.CreateInterface()->CreateSampler({.minFilter = EFilterMode::Linear, .magFilter = EFilterMode::Linear, .name = "SampleLinear"})};
        RHI::UniquePtr<ResourceSet> tintSet{ctx.rhi.CreateInterface()->CreateResourceSet(tintLayout)};
        std::array<RHI::UniquePtr<ResourceSet>, 2> rowSets;
        for (RHI::UniquePtr<ResourceSet>& set : rowSets) {
            set.reset(ctx.rhi.CreateInterface()->CreateResourceSet(textureLayout));
        }
        if (!target->IsValid() || !pipeline.IsValid() || !tints->IsValid() || tints->GetMapped() == nullptr || !checker || !stripes ||
            !nearest->IsValid() || !linear->IsValid() || !tintSet->IsValid() || !rowSets[0]->IsValid() || !rowSets[1]->IsValid()) {
            return {.error = "failed to create the target, pipeline, buffer, textures, samplers or sets"};
        }

        for (uint32_t i = 0; i < TINTS.size(); ++i) {
            std::memcpy(static_cast<uint8_t*>(tints->GetMapped()) + i * TINT_STRIDE, TINTS[i].data(), sizeof(TINTS[i]));
        }
        tintSet->UpdateUBO(0, *tints, TINT_STRIDE, 0);
        tintSet->UpdateUBO(1, *tints, TINT_STRIDE, TINT_STRIDE);
        tintSet->Apply();
        for (uint32_t row = 0; row < rowSets.size(); ++row) {
            //! The second row swaps both arrays
            rowSets[row]->UpdateTexture(0, row, *checker);
            rowSets[row]->UpdateTexture(0, 1 - row, *stripes);
            rowSets[row]->UpdateSampler(2, row, *nearest);
            rowSets[row]->UpdateSampler(2, 1 - row, *linear);
            rowSets[row]->UpdateUBO(4, *tints, TINT_STRIDE, (2 + row) * TINT_STRIDE);
            rowSets[row]->Apply();
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        encoder->BindResourceSet(*pipeline.pipeline, 0, *tintSet);
        for (uint32_t row = 0; row < rowSets.size(); ++row) {
            encoder->BindResourceSet(*pipeline.pipeline, 1, *rowSets[row]);
            encoder->SetPushConstants(*pipeline.pipeline, &row, sizeof(row));
            encoder->Draw({.vertexCount = 6, .instanceCount = 5});
        }
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
