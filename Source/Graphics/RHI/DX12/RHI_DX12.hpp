#ifndef SHIFT_RHI_DX12_HPP
#define SHIFT_RHI_DX12_HPP

#include "DX12Include.hpp"

namespace Shift {
    template<>
    inline void RenderHardwareInterface<RHI::DX12>::WaitForGPU() {
        TimelineSemaphore lockSem{m_local.device.get(), 0};
        m_local.device->GetGraphicsQueue()->Signal(lockSem.DX_Get(), 1);
        lockSem.Wait(1);
    }

    template<>
    inline const RHICapabilities& RenderHardwareInterface<RHI::DX12>::GetCapabilities() const {
        return m_local.device->GetCapabilities();
    }

    template<>
    inline Pipeline* RenderHardwareInterface<RHI::DX12>::HandleCreator::CreatePipeline(const PipelineDescriptor& desc, const std::vector<ShaderStageDesc>& shaders) {
        return new Pipeline{m_backend->m_local.device.get(), desc, shaders};
    }

    template<>
    inline ResourceSet* RenderHardwareInterface<RHI::DX12>::HandleCreator::CreateResourceSet(const PipelineLayoutDescriptor& desc) { SRHI_NOT_IMPLEMENTED(); }

    template<>
    inline EAcquireResult RenderHardwareInterface<RHI::DX12>::AcquireFrameImage(FrameImage& out) { SRHI_NOT_IMPLEMENTED(); }

    template<>
    inline bool RenderHardwareInterface<RHI::DX12>::Present(const FrameImage& image, bool* needsResize) { SRHI_NOT_IMPLEMENTED(); }
} // Shift

#endif //SHIFT_RHI_DX12_HPP
