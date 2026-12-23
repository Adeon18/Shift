#ifndef SHIFT_DX12SEMAPHORE_HPP
#define SHIFT_DX12SEMAPHORE_HPP

#include <cstdint>

#include "DX12Device.hpp"
#include "../Common/Semaphore.hpp"

namespace Shift::DX12 {
    class TimelineSemaphore {
        friend CommandBuffer;
    public:
        TimelineSemaphore(const Device* device, uint64_t initialValue);

        [[nodiscard]] bool IsValid() const;
        [[nodiscard]] uint64_t GetCurrentValue() const;
        void SetDebugName(const char* name) const;
        void Wait(uint64_t value);

        //! TODO: Private but than RHi wait for gpu will break
        [[nodiscard]] ID3D12Fence* DX_Get() const { return m_fence.Get() ;}

        ~TimelineSemaphore();
    private:

        const Device* m_device;
        //! This is used for both CPU and GPU in DX12 but shift will treat it as a GPU semaphore for user, and as a CPU
        //! fence on private Dx12 logic
        ComPtr<ID3D12Fence> m_fence = nullptr;
        // HANDLE m_fenceEvent;
        bool m_valid = false;
    };

    ASSERT_INTERFACE(ITimelineSemaphore, TimelineSemaphore);
} // Shift::DX12

#endif //SHIFT_DX12SEMAPHORE_HPP
