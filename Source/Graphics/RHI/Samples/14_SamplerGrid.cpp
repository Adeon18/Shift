#include "Samples.hpp"

#include <array>

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        //! PushConstants of 14_SamplerGrid.slang
        struct Quad {
            float center[2];
            float halfSize[2];
            float uvMin;
            float uvMax;
            float tilt;
            uint32_t samplerIdx;
        };

        struct Cell {
            SamplerDescriptor sampler;
            float uvMin;
            float uvMax;
            float tilt = 1.0f;
        };

        SamplerDescriptor MakeSampler(ESamplerAddressMode u, ESamplerAddressMode v) {
            return {
                .mipFilter = EMipMapMode::Linear,
                .minFilter = EFilterMode::Linear,
                .magFilter = EFilterMode::Linear,
                .addressModeU = u,
                .addressModeV = v,
                .name = "SampleSampler",
            };
        }
    }

    SampleOutput RunSamplerGrid(SampleContext& ctx) {
        constexpr uint32_t COLUMNS = 4;
        constexpr uint32_t ROWS = 3;
        using enum ESamplerAddressMode;

        SamplerDescriptor lodBias = MakeSampler(Repeat, Repeat);
        lodBias.mipLodBias = 3.0f;
        SamplerDescriptor minLod = MakeSampler(Repeat, Repeat);
        minLod.minLod = 6.0f;
        SamplerDescriptor maxLod = MakeSampler(Repeat, Repeat);
        maxLod.maxLod = 0.0f;
        SamplerDescriptor nearestMip = MakeSampler(Repeat, Repeat);
        nearestMip.mipFilter = EMipMapMode::Nearest;
        //! Between the 2x2 and the 1x1 level
        nearestMip.minLod = 7.4f;
        nearestMip.maxLod = 7.4f;
        //! The bias blurs whole quadrants away where the filter is isotropic
        SamplerDescriptor isotropic = MakeSampler(Repeat, Repeat);
        isotropic.mipLodBias = 4.0f;
        SamplerDescriptor anisotropic = isotropic;
        anisotropic.maxAnisotropy = 16.0f;

        const std::array<Cell, COLUMNS * ROWS> cells{{
            {MakeSampler(Repeat, Repeat), -1.0f, 2.0f},
            {MakeSampler(RepeatMirror, RepeatMirror), -1.0f, 2.0f},
            {MakeSampler(ClampEdge, ClampEdge), -1.0f, 2.0f},
            {MakeSampler(ClampBorder, ClampBorder), -1.0f, 2.0f},

            {MakeSampler(Repeat, Repeat), 0.0f, 6.0f},
            {lodBias, 0.0f, 6.0f},
            {minLod, 0.0f, 6.0f},
            {maxLod, 0.0f, 6.0f},

            {nearestMip, 0.0f, 1.0f},
            {isotropic, 0.0f, 4.0f, 12.0f},
            {anisotropic, 0.0f, 4.0f, 12.0f},
            {MakeSampler(ClampEdge, Repeat), -1.0f, 2.0f},
        }};

        const PipelineLayoutDescriptor layout{.bindings = {
            {.binding = 0, .type = EBindingType::Sampler, .count = 16, .isBindless = true, .updateAfterBind = true},
            {.binding = 1, .type = EBindingType::SampledImage, .count = 16, .isBindless = true, .updateAfterBind = true},
        }};
        PipelineDescriptor desc;
        desc.descriptorLayouts = {layout};
        desc.pushConstants = PushConstantRange{.size = sizeof(Quad)};

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "14_SamplerGrid", desc);
        RHI::UniquePtr<Texture> texture = CreateFilledTexture(ctx.rhi, 256, 256, MakePattern(256), "SamplePattern", 9);
        RHI::UniquePtr<ResourceSet> set{ctx.rhi.CreateInterface()->CreateResourceSet(layout)};
        if (!target->IsValid() || !pipeline.IsValid() || !texture || !set->IsValid()) {
            return {.error = "failed to create the target, pipeline, texture or set"};
        }
        std::array<RHI::UniquePtr<Sampler>, COLUMNS * ROWS> samplers;
        for (uint32_t i = 0; i < cells.size(); ++i) {
            samplers[i].reset(ctx.rhi.CreateInterface()->CreateSampler(cells[i].sampler));
            if (!samplers[i]->IsValid()) {
                return {.error = "failed to create sampler " + std::to_string(i)};
            }
            set->UpdateSampler(0, i, *samplers[i]);
        }
        set->UpdateTexture(1, 0, *texture);
        set->Apply();

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        encoder->BindResourceSet(*pipeline.pipeline, 0, *set);
        for (uint32_t i = 0; i < cells.size(); ++i) {
            const Quad quad{
                .center = {-0.75f + 0.5f * static_cast<float>(i % COLUMNS), 0.66f - 0.66f * static_cast<float>(i / COLUMNS)},
                .halfSize = {0.23f, 0.3f},
                .uvMin = cells[i].uvMin,
                .uvMax = cells[i].uvMax,
                .tilt = cells[i].tilt,
                .samplerIdx = i,
            };
            encoder->SetPushConstants(*pipeline.pipeline, &quad, sizeof(quad));
            encoder->Draw({.vertexCount = 6});
        }
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
