#include "Samples.hpp"

#include <array>

#include "Harness.hpp"

namespace Shift::Samples {
    namespace {
        //! PushConstants::shape in 08_RasterGrid.slang
        enum class EShape : uint32_t { Triangles, Strip, Lines, LineStrip, Points };

        struct Cell {
            EShape shape = EShape::Triangles;
            uint32_t vertexCount = 6;
            EPrimitiveTopology topology = EPrimitiveTopology::TriangleList;
            ECullMode cullMode = ECullMode::None;
            EWindingOrder windingOrder = EWindingOrder::CounterClockwise;
        };

        constexpr uint32_t COLUMNS = 4;
        constexpr uint32_t ROWS = 3;
        constexpr uint32_t SCISSOR_CELL = 9;
        constexpr uint32_t OFFSCREEN_CELL = 11;

        constexpr std::array<Cell, COLUMNS * ROWS> CELLS{{
            {.cullMode = ECullMode::None},
            {.cullMode = ECullMode::Back},
            {.cullMode = ECullMode::Front},
            {.shape = EShape::Strip, .vertexCount = 7, .topology = EPrimitiveTopology::TriangleStrip},

            {.cullMode = ECullMode::None, .windingOrder = EWindingOrder::Clockwise},
            {.cullMode = ECullMode::Back, .windingOrder = EWindingOrder::Clockwise},
            {.cullMode = ECullMode::Front, .windingOrder = EWindingOrder::Clockwise},
            {.shape = EShape::Lines, .vertexCount = 128, .topology = EPrimitiveTopology::LineList},

            {.shape = EShape::Points, .vertexCount = 64 * 64, .topology = EPrimitiveTopology::PointList},
            {},
            {.shape = EShape::LineStrip, .vertexCount = 129, .topology = EPrimitiveTopology::LineStrip},
            {},
        }};
    }

    SampleOutput RunRasterGrid(SampleContext& ctx) {
        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        std::array<GraphicsPipeline, CELLS.size()> pipelines;
        for (uint32_t i = 0; i < CELLS.size(); ++i) {
            PipelineDescriptor desc;
            desc.topology = CELLS[i].topology;
            desc.rasterizerStateDesc.cullMode = CELLS[i].cullMode;
            desc.rasterizerStateDesc.windingOrder = CELLS[i].windingOrder;
            desc.pushConstants = PushConstantRange{.size = sizeof(EShape), .stageFlags = EBindingVisibility::Vertex};
            pipelines[i] = CreateGraphicsPipeline(ctx.rhi, "08_RasterGrid", desc);
            if (!pipelines[i].IsValid()) {
                return {.error = "failed to create pipeline " + std::to_string(i)};
            }
        }
        if (!target->IsValid()) {
            return {.error = "failed to create the target"};
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        BeginColorPass(*encoder, *target);
        const uint32_t width = ctx.width / COLUMNS;
        const uint32_t height = ctx.height / ROWS;
        for (uint32_t i = 0; i < CELLS.size(); ++i) {
            const uint32_t x = i % COLUMNS * width;
            const uint32_t y = i / COLUMNS * height;
            Viewport viewport{static_cast<float>(x), static_cast<float>(y), static_cast<float>(width), static_cast<float>(height), 0.0f, 1.0f};
            Rect2D scissor{{static_cast<int32_t>(x), static_cast<int32_t>(y)}, {width, height}};
            if (i == SCISSOR_CELL) {
                scissor = {{static_cast<int32_t>(x + width / 4), static_cast<int32_t>(y + height / 4)}, {width / 2, height / 4}};
            } else if (i == OFFSCREEN_CELL) {
                viewport.x += static_cast<float>(width / 2);
                viewport.y += static_cast<float>(height / 4);
            }
            encoder->SetViewport(viewport);
            encoder->SetScissor(scissor);
            encoder->BindGraphicsPipeline(*pipelines[i].pipeline);
            encoder->SetPushConstants(*pipelines[i].pipeline, &CELLS[i].shape, sizeof(EShape));
            encoder->Draw({.vertexCount = CELLS[i].vertexCount});
        }
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
