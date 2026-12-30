//
// Created by ade0n on 12/17/2026.
//

#ifndef SHIFT_DX12DESCRIPTORHEAP_H
#define SHIFT_DX12DESCRIPTORHEAP_H

#include "../DX12Include.hpp"

#include <vector>

namespace Shift {
    namespace DX12 {
        class Device;
        static constexpr uint32_t MAX_RTV_DESCRIPTORS = 256;
        static constexpr uint32_t MAX_DSV_DESCRIPTORS = 64;
        class DX12DescriptorHeap {
            friend Device;
        public:
            DX12DescriptorHeap()=default;
            DX12DescriptorHeap(const Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type, uint32_t numDescriptors);

            [[nodiscard]] bool IsValid() const { return m_valid; }

            [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE GetNextCPUDescriptorHandle() const;
            void Free(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;

            ~DX12DescriptorHeap()=default;

        private:
            const Device* m_device;
            ComPtr<ID3D12DescriptorHeap> m_heap;
            D3D12_DESCRIPTOR_HEAP_TYPE m_type;
            uint32_t m_descriptorSize;
            bool m_valid = false;

            uint32_t m_capacity = 0;
            mutable uint32_t m_used = 0;
            mutable std::vector<D3D12_CPU_DESCRIPTOR_HANDLE> m_freeHandles;
            mutable D3D12_CPU_DESCRIPTOR_HANDLE m_nextFreeCPUHandle;
        };
    } // DX12
} // Shift

#endif //SHIFT_DX12DESCRIPTORHEAP_H