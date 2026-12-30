#ifndef SHIFT_RHI_SAMPLES_HPP
#define SHIFT_RHI_SAMPLES_HPP

#include "Sample.hpp"

namespace Shift::Samples {
    //! Input of 02_VertexBuffer.slang, also drawn by 04_Indexed
    struct ColorVertex {
        float position[2];
        float color[3];
    };
    PipelineDescriptor ColorVertexPipelineDescriptor();

    //! Four coloured quadrants, a gradient and a 2-texel checker, so orientation, filtering and mips all show. RGBA8
    std::vector<uint8_t> MakePattern(uint32_t size);

    SampleOutput RunClear(SampleContext& ctx);
    SampleOutput RunTriangle(SampleContext& ctx);
    SampleOutput RunVertexBuffer(SampleContext& ctx);
    SampleOutput RunPushConstants(SampleContext& ctx);
    SampleOutput RunIndexed(SampleContext& ctx);
    SampleOutput RunInstanced(SampleContext& ctx);
    SampleOutput RunUniformBuffer(SampleContext& ctx);
    SampleOutput RunDrawParameters(SampleContext& ctx);
    SampleOutput RunRasterGrid(SampleContext& ctx);
    SampleOutput RunDepth(SampleContext& ctx);
    SampleOutput RunBufferPull(SampleContext& ctx);
    SampleOutput RunBindlessTexture(SampleContext& ctx);
    SampleOutput RunBindingLayout(SampleContext& ctx);
    SampleOutput RunMipChain(SampleContext& ctx);
    SampleOutput RunSamplerGrid(SampleContext& ctx);
} // Shift::Samples

#endif //SHIFT_RHI_SAMPLES_HPP
