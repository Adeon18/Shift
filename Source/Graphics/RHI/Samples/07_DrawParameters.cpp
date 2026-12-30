#include "Samples.hpp"

#include <array>
#include <cstddef>

#include "Harness.hpp"

namespace Shift::Samples {
    //! One cell per draw parameter, the instance offset picks the cell
    SampleOutput RunDrawParameters(SampleContext& ctx) {
        constexpr std::array VERTICES{
            //! 0: triangle
            ColorVertex{{-0.2f, -0.3f}, {1.0f, 0.2f, 0.2f}},
            ColorVertex{{0.2f, -0.3f}, {1.0f, 0.2f, 0.2f}},
            ColorVertex{{0.0f, 0.3f}, {1.0f, 0.2f, 0.2f}},
            //! 3: triangle pointing down
            ColorVertex{{-0.2f, 0.3f}, {0.2f, 0.4f, 1.0f}},
            ColorVertex{{0.0f, -0.3f}, {0.2f, 0.4f, 1.0f}},
            ColorVertex{{0.2f, 0.3f}, {0.2f, 0.4f, 1.0f}},
            //! 6: quad
            ColorVertex{{-0.2f, -0.3f}, {0.2f, 0.9f, 0.2f}},
            ColorVertex{{0.2f, -0.3f}, {0.2f, 0.9f, 0.2f}},
            ColorVertex{{0.2f, 0.3f}, {0.2f, 0.9f, 0.2f}},
            ColorVertex{{-0.2f, 0.3f}, {0.2f, 0.9f, 0.2f}},
        };
        //! The last three only work as 32-bit indices
        constexpr std::array<uint32_t, 12> INDICES{0, 1, 2, 0, 1, 2, 2, 3, 0, 65536, 65537, 65538};

        std::array<float, 8 * 2> offsets{};
        for (uint32_t i = 0; i < 8; ++i) {
            offsets[i * 2 + 0] = -0.75f + 0.5f * static_cast<float>(i % 4);
            offsets[i * 2 + 1] = i < 4 ? 0.5f : -0.5f;
        }

        PipelineDescriptor desc;
        desc.vertexConfig.vertexBindings = {
            {.binding = 0, .stride = sizeof(ColorVertex), .inputRate = EVertexInputRate::PerVertex},
            {.binding = 1, .stride = 2 * sizeof(float), .inputRate = EVertexInputRate::PerInstance},
        };
        desc.vertexConfig.attributeDescs = {
            {.location = 0, .binding = 0, .offset = offsetof(ColorVertex, position), .format = EVertexAttributeFormat::R32G32_SignedFloat},
            {.location = 1, .binding = 0, .offset = offsetof(ColorVertex, color), .format = EVertexAttributeFormat::R32G32B32_SignedFloat},
            {.location = 2, .binding = 1, .offset = 0, .format = EVertexAttributeFormat::R32G32_SignedFloat},
        };

        RHI::UniquePtr<Texture> target = CreateColorTarget(ctx);
        GraphicsPipeline pipeline = CreateGraphicsPipeline(ctx.rhi, "07_DrawParameters", desc);
        RHI::UniquePtr<Buffer> vertices = CreateFilledBuffer(ctx.rhi, EBufferType::Vertex, std::as_bytes(std::span(VERTICES)), "SampleVertices");
        RHI::UniquePtr<Buffer> indices = CreateFilledBuffer(ctx.rhi, EBufferType::Index, std::as_bytes(std::span(INDICES)), "SampleIndices");
        RHI::UniquePtr<Buffer> instances = CreateFilledBuffer(ctx.rhi, EBufferType::Vertex, std::as_bytes(std::span(offsets)), "SampleInstances");
        if (!target->IsValid() || !pipeline.IsValid() || !vertices || !indices || !instances) {
            return {.error = "failed to create the target, pipeline or buffers"};
        }

        RenderContextEncoder* encoder = BeginGraphicsCmds(ctx.rhi);
        if (encoder == nullptr) {
            return {.error = "BeginCmds failed"};
        }
        encoder->TransitionBuffer(*vertices, EPipelineStageFlags::VertexAttributeInputBit, EAccessFlags::VertexAttributeReadBit);
        encoder->TransitionBuffer(*instances, EPipelineStageFlags::VertexAttributeInputBit, EAccessFlags::VertexAttributeReadBit);
        encoder->TransitionBuffer(*indices, EPipelineStageFlags::IndexInputBit, EAccessFlags::IndexReadBit);
        BeginColorPass(*encoder, *target);
        encoder->BindGraphicsPipeline(*pipeline.pipeline);
        std::array<BufferOpDescriptor, 2> buffers{{{vertices.get(), 0u}, {instances.get(), 0u}}};
        encoder->BindVertexBuffers(*pipeline.pipeline, buffers, 0);
        encoder->BindIndexBuffer({indices.get(), 0u}, EIndexSize::UInt32);

        encoder->Draw({.vertexCount = 3});
        encoder->Draw({.vertexCount = 3, .firstVertex = 3, .firstInstance = 1});
        encoder->DrawIndexed({.indexCount = 3, .vertexOffset = 3, .firstInstance = 2});
        encoder->DrawIndexed({.indexCount = 6, .firstIndex = 3, .vertexOffset = 6, .firstInstance = 3});
        encoder->DrawIndexed({.indexCount = 6, .instanceCount = 2, .firstIndex = 3, .vertexOffset = 6, .firstInstance = 4});
        encoder->DrawIndexed({.indexCount = 3, .firstIndex = 9, .vertexOffset = 3 - 65536, .firstInstance = 6});

        encoder->BindVertexBuffer(*pipeline.pipeline, {vertices.get(), 6 * sizeof(ColorVertex)}, 0);
        encoder->BindIndexBuffer({indices.get(), 3 * sizeof(uint32_t)}, EIndexSize::UInt32);
        encoder->DrawIndexed({.indexCount = 6, .firstInstance = 7});
        encoder->EndRenderPass();

        return SubmitAndReadback(ctx.rhi, *target);
    }
} // Shift::Samples
