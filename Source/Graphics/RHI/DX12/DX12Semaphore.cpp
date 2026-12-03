#include "DX12Semaphore.hpp"

#include "../Common/NotImplemented.hpp"

#include "Utility/DX12UtilCore.hpp"

namespace Shift::DX12 {
    TimelineSemaphore::TimelineSemaphore(const Device* device, uint64_t initialValue): m_device{device} {
        m_fence = m_device->CreateFence(initialValue, D3D12_FENCE_FLAG_NONE);
        if (!m_fence) {return; }
        // m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        // if (!m_fenceEvent) {return;}
        m_valid = true;
    }

    bool TimelineSemaphore::IsValid() const { return m_valid; }

    uint64_t TimelineSemaphore::GetCurrentValue() const { return m_fence->GetCompletedValue(); }

    void TimelineSemaphore::SetDebugName(const char* name) const { m_fence->SetName(Util::DXStrToWide(name).c_str()); }

    void TimelineSemaphore::Wait(uint64_t value) {
        if (GetCurrentValue() < value) {
            m_fence->SetEventOnCompletion(value, nullptr);
        }
    }

    TimelineSemaphore::~TimelineSemaphore() = default;
} // Shift::DX12
