#include "Samples.hpp"

#include <array>

namespace Shift::Samples {
    namespace {
        constexpr std::array SAMPLES{
            //! A threshold below the default is under what one broken cell of that sample measures
            Sample{"00_clear", &RunClear},
            Sample{"01_triangle", &RunTriangle},
            Sample{"02_vertex_buffer", &RunVertexBuffer},
            Sample{"03_push_constants", &RunPushConstants},
            Sample{"04_indexed", &RunIndexed},
            Sample{"05_instanced", &RunInstanced},
            Sample{"06_uniform_buffer", &RunUniformBuffer},
            Sample{"07_draw_parameters", &RunDrawParameters, 0.01f},
            Sample{"08_raster_grid", &RunRasterGrid, 0.005f},
            Sample{"09_depth", &RunDepth, 0.01f},
            Sample{"10_buffer_pull", &RunBufferPull},
            Sample{"11_bindless_texture", &RunBindlessTexture},
            Sample{"12_binding_layout", &RunBindingLayout},
            Sample{"13_mip_chain", &RunMipChain, 0.01f},
            Sample{"14_sampler_grid", &RunSamplerGrid, 0.01f},
        };
    }

    std::span<const Sample> GetSamples() {
        return SAMPLES;
    }
} // Shift::Samples
