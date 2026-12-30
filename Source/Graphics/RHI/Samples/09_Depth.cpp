#include "Samples.hpp"

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        //! PushConstants of 09_Depth.slang
        struct Quad {
            float color[4];
            float center[2];
            float halfSize[2];
            float depthLeft;
            float depthRight;
        };

        constexpr float RED[4] = {0.9f, 0.2f, 0.2f, 1.0f};
        constexpr float BLUE[4] = {0.2f, 0.4f, 1.0f, 1.0f};
        constexpr float YELLOW[4] = {1.0f, 0.8f, 0.1f, 1.0f};

        Quad MakeQuad(const float (&color)[4], float x, float y, float halfWidth, float halfHeight, float depthLeft, float depthRight) {
            return {{color[0], color[1], color[2], color[3]}, {x, y}, {halfWidth, halfHeight}, depthLeft, depthRight};
        }

        GraphicsPipeline CreateDepthPipeline(RenderBackend& rhi, ECompareOperation function, bool write) {
            PipelineDescriptor desc;
            desc.pushConstants = PushConstantRange{.size = sizeof(Quad)};
            desc.depthStencilConfig = {
                .depthFormat = SAMPLE_DEPTH_FORMAT,
                .depthTestEnabled = true,
                .depthWriteEnabled = write,
                .depthFunction = function,
            };
            return CreateGraphicsPipeline(rhi, "09_Depth", desc);
        }
    }

    SampleOutput RunDepth(SampleContext& ctx) {
        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        RHI::UniquePtr<Texture> depth = CreateDepthTarget(ctx);
        GraphicsPipeline less = CreateDepthPipeline(ctx.rhi, ECompareOperation::Less, true);
        GraphicsPipeline lessNoWrite = CreateDepthPipeline(ctx.rhi, ECompareOperation::Less, false);
        GraphicsPipeline greater = CreateDepthPipeline(ctx.rhi, ECompareOperation::Greater, true);
        if (!target->IsValid() || !depth->IsValid() || !less.IsValid() || !lessNoWrite.IsValid() || !greater.IsValid()) {
            return {.error = "failed to create the targets or pipelines"};
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target, SAMPLE_CLEAR_COLOR, depth.get());
        const auto draw = [encoder](const GraphicsPipeline& pipeline, const Quad& quad) {
            encoder->BindGraphicsPipeline(*pipeline.pipeline);
            encoder->SetPushConstants(*pipeline.pipeline, &quad, sizeof(quad));
            encoder->Draw({.vertexCount = 6});
        };

        //! Left: blue is behind red although drawn later, yellow cuts through both
        draw(less, MakeQuad(RED, -0.7f, 0.2f, 0.2f, 0.4f, 0.3f, 0.3f));
        draw(less, MakeQuad(BLUE, -0.6f, -0.2f, 0.2f, 0.4f, 0.6f, 0.6f));
        draw(less, MakeQuad(YELLOW, -0.65f, 0.0f, 0.28f, 0.15f, 0.0f, 0.9f));

        //! Middle: red is nearer but wrote no depth, so blue covers it
        draw(lessNoWrite, MakeQuad(RED, -0.05f, 0.2f, 0.2f, 0.4f, 0.3f, 0.3f));
        draw(less, MakeQuad(BLUE, 0.05f, -0.2f, 0.2f, 0.4f, 0.6f, 0.6f));

        //! Right: farther than red but not than the cleared depth, so blue only shows on top of red
        draw(less, MakeQuad(RED, 0.6f, 0.2f, 0.2f, 0.4f, 0.3f, 0.3f));
        draw(greater, MakeQuad(BLUE, 0.7f, -0.2f, 0.2f, 0.4f, 0.6f, 0.6f));
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
