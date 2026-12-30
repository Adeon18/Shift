#include "Samples.hpp"

#include <array>

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        //! PushConstants of 11_BindlessTexture.slang
        struct Quad {
            float center[2];
            float halfSize[2];
            uint32_t textureIdx;
            uint32_t samplerIdx;
        };
    }

    std::vector<uint8_t> MakePattern(uint32_t size) {
        constexpr uint8_t QUADRANTS[4][3] = {{255, 60, 60}, {60, 220, 60}, {70, 110, 255}, {255, 220, 40}};
        std::vector<uint8_t> rgba(size_t(size) * size * 4);
        for (uint32_t y = 0; y < size; ++y) {
            for (uint32_t x = 0; x < size; ++x) {
                const uint8_t (&color)[3] = QUADRANTS[(y * 2 / size) * 2 + x * 2 / size];
                const uint32_t checker = (x / 2 + y / 2) % 2 == 0 ? 256 : 128;
                const uint32_t shade = checker * (size + x) / (size * 2);
                uint8_t* texel = &rgba[(size_t(y) * size + x) * 4];
                for (uint32_t c = 0; c < 3; ++c) {
                    texel[c] = static_cast<uint8_t>(color[c] * shade / 256);
                }
                texel[3] = 255;
            }
        }
        return rgba;
    }

    SampleOutput RunBindlessTexture(SampleContext& ctx) {
        constexpr uint32_t PATTERN_SLOT = 2;
        constexpr uint32_t CHECKER_SLOT = 9;
        constexpr uint32_t NEAREST_SLOT = 1;
        constexpr uint32_t LINEAR_SLOT = 6;
        constexpr std::array<uint8_t, 16> CHECKER{255, 255, 255, 255, 200, 40, 160, 255, 200, 40, 160, 255, 255, 255, 255, 255};

        const PipelineLayoutDescriptor layout{.bindings = {
            {.binding = 0, .type = EBindingType::Sampler, .count = 16, .isBindless = true, .updateAfterBind = true},
            {.binding = 1, .type = EBindingType::SampledImage, .count = 16, .isBindless = true, .updateAfterBind = true},
        }};
        PipelineDescriptor desc;
        desc.descriptorLayouts = {layout};
        desc.pushConstants = PushConstantRange{.size = sizeof(Quad)};

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "11_BindlessTexture", desc);
        RHI::UniquePtr<Texture> pattern = CreateFilledTexture(ctx.rhi, 256, 256, MakePattern(256), "SamplePattern");
        RHI::UniquePtr<Texture> checker = CreateFilledTexture(ctx.rhi, 2, 2, CHECKER, "SampleChecker");
        RHI::UniquePtr<Sampler> nearest{ctx.rhi.CreateInterface()->CreateSampler({.name = "SampleNearest"})};
        RHI::UniquePtr<Sampler> linear{ctx.rhi.CreateInterface()->CreateSampler({.minFilter = EFilterMode::Linear, .magFilter = EFilterMode::Linear, .name = "SampleLinear"})};
        RHI::UniquePtr<ResourceSet> set{ctx.rhi.CreateInterface()->CreateResourceSet(layout)};
        if (!target->IsValid() || !pipeline.IsValid() || !pattern || !checker || !nearest->IsValid() || !linear->IsValid() || !set->IsValid()) {
            return {.error = "failed to create the target, pipeline, textures, samplers or set"};
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        encoder->BindResourceSet(*pipeline.pipeline, 0, *set);
        constexpr std::array<Quad, 4> QUADS{{
            {{-0.5f, 0.5f}, {0.4f, 0.4f}, PATTERN_SLOT, NEAREST_SLOT},
            {{0.5f, 0.5f}, {0.4f, 0.4f}, PATTERN_SLOT, LINEAR_SLOT},
            {{-0.5f, -0.5f}, {0.4f, 0.4f}, CHECKER_SLOT, NEAREST_SLOT},
            {{0.5f, -0.5f}, {0.4f, 0.4f}, CHECKER_SLOT, LINEAR_SLOT},
        }};
        for (const Quad& quad : QUADS) {
            encoder->SetPushConstants(*pipeline.pipeline, &quad, sizeof(quad));
            encoder->Draw({.vertexCount = 6});
        }
        encoder->EndRenderPass();

        //! After the bind on purpose, updateAfterBind allows it until the submit
        set->UpdateTexture(1, PATTERN_SLOT, *pattern);
        set->UpdateTexture(1, CHECKER_SLOT, *checker);
        set->UpdateSampler(0, NEAREST_SLOT, *nearest);
        set->UpdateSampler(0, LINEAR_SLOT, *linear);
        set->Apply();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
