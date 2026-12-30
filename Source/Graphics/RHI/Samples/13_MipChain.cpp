#include "Samples.hpp"

#include <array>

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        //! PushConstants of 13_MipChain.slang
        struct Quad {
            float center[2];
            float halfSize[2];
            float lod;
        };
    }

    SampleOutput RunMipChain(SampleContext& ctx) {
        const PipelineLayoutDescriptor layout{.bindings = {
            {.binding = 0, .type = EBindingType::SampledImage},
            {.binding = 1, .type = EBindingType::Sampler},
        }};
        PipelineDescriptor desc;
        desc.descriptorLayouts = {layout};
        desc.pushConstants = PushConstantRange{.size = sizeof(Quad)};

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "13_MipChain", desc);
        RHI::UniquePtr<Texture> texture = CreateFilledTexture(ctx.rhi, 256, 256, MakePattern(256), "SampleMips", 9);
        RHI::UniquePtr<Sampler> sampler{ctx.rhi.CreateInterface()->CreateSampler({.name = "SampleNearest"})};
        RHI::UniquePtr<ResourceSet> set{ctx.rhi.CreateInterface()->CreateResourceSet(layout)};
        if (!target->IsValid() || !pipeline.IsValid() || !texture || !sampler->IsValid() || !set->IsValid()) {
            return {.error = "failed to create the target, pipeline, texture, sampler or set"};
        }
        set->UpdateTexture(0, 0, *texture);
        set->UpdateSampler(1, 0, *sampler);
        set->Apply();

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        encoder->BindResourceSet(*pipeline.pipeline, 0, *set);
        constexpr std::array<Quad, 4> QUADS{{
            {{-0.5f, 0.5f}, {0.4f, 0.4f}, 0.0f},
            {{0.5f, 0.5f}, {0.4f, 0.4f}, 3.0f},
            {{-0.5f, -0.5f}, {0.4f, 0.4f}, 5.0f},
            {{0.5f, -0.5f}, {0.4f, 0.4f}, 8.0f},
        }};
        for (const Quad& quad : QUADS) {
            encoder->SetPushConstants(*pipeline.pipeline, &quad, sizeof(quad));
            encoder->Draw({.vertexCount = 6});
        }
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
