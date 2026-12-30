#ifndef SHIFT_DX12PIPELINE_HPP
#define SHIFT_DX12PIPELINE_HPP

#include "DX12Device.hpp"
#include "../Common/Pipeline.hpp"

namespace Shift::DX12 {
    class Pipeline {
        friend CommandBuffer;
    public:
        Pipeline(const Device* device, PipelineDescriptor desc, const std::vector<ShaderStageDesc>& shaders);

        [[nodiscard]] bool IsValid() const;
        [[nodiscard]] const PipelineDescriptor& GetDescriptor() const;

        //! TODO: [ARCHITECTURE] Do we really need the createSignature here
        void Rebuild(bool createSignature, std::span<const ShaderStageDesc> stages);

        void ReleaseRetired();

        ~Pipeline();
    private:
        void InitInternal(bool createSignature, const std::vector<ShaderStageDesc> &shaders);

        void InitGraphics(const std::vector<ShaderStageDesc> &shaders);
        void InitCompute(const std::vector<ShaderStageDesc> &shaders);

        PipelineDescriptor m_descriptor;

        const Device* m_device = nullptr;
        ComPtr<ID3D12PipelineState> m_pso = nullptr;
        ComPtr<ID3D12RootSignature> m_rootSignature = nullptr;

        std::vector<ComPtr<ID3D12PipelineState>> m_retiredHandles;

        struct SetParams { uint32_t resources = UINT32_MAX; uint32_t samplers = UINT32_MAX; };
        std::vector<SetParams> m_setParams;
    };

    ASSERT_INTERFACE(IPipeline, Pipeline);
} // Shift::DX12

#endif //SHIFT_DX12PIPELINE_HPP
