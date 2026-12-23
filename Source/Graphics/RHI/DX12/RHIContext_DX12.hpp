#ifndef SHIFT_RHICONTEXT_DX12_HPP
#define SHIFT_RHICONTEXT_DX12_HPP

namespace Shift {
    template<>
    //! TODO [ARCHITECTURE]: API AGNOSTIC SOMEHOW???
    inline bool RHIContext<RHI::DX12>::Init(RHILocal<RHI::DX12>* local, EContextType type, bool secondary) {
        m_local = local;
        m_type = type;
        m_isSecondary = secondary; //! This is bullshit for dx TODO

        m_cmdPool = RHI::CreateUnique<CommandPool>(m_local->device.get(), GetQueueType(m_type));

        SRHI_CHECK_CRITICAL(m_cmdPool->IsValid(), "Failed to initialize command pool");

        m_cmdBuffer = RHI::CreateUnique<CommandBuffer>(m_local->device.get(), *m_cmdPool);
        SRHI_CHECK_CRITICAL(m_cmdBuffer->IsValid(), "Failed to init command buffer!");

        m_tracker = RHI::CreateUnique<ResourceStateTracker<RHI::DX12>>();
        m_encoder = RHIEncoder<RHI::DX12>{m_cmdBuffer.get(), m_tracker.get()};

        return true;
    }

    template<>
    inline bool RHIContext<RHI::DX12>::SubmitToQueue(std::span<TimelineSemaphore*> waitSems, std::span<uint64_t> waitVals,
                std::span<TimelineSemaphore*> sigSems, std::span<uint64_t> sigVals, const FrameImage* presentImage)
    {
        //! TODO: No queue handoffs for dx12 bug I assume I would still need to do some stuff?
        return m_cmdBuffer->Submit(waitSems, waitVals, sigSems, sigVals);
    }

    template<>
    inline void RHIContext<RHI::DX12>::FlushPendingAcquires() { SRHI_NOT_IMPLEMENTED(); }

    template<>
    inline void RHIEncoder<RHI::DX12>::ReleaseQueueOwnership(Texture& texture, EContextType dstContext,
        EResourceLayout dstLayout, EPipelineStageFlags dstStage) { SRHI_NOT_IMPLEMENTED(); }
} // Shift

#endif //SHIFT_RHICONTEXT_DX12_HPP
