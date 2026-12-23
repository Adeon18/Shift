//
// Created by ade0n on 12/17/2026.
//

#include "DX12DescriptorHeap.hpp"
#include "../DX12Device.hpp"

namespace Shift {
    namespace DX12 {

        DX12DescriptorHeap::DX12DescriptorHeap(const Device *device, D3D12_DESCRIPTOR_HEAP_TYPE type, uint32_t numDescriptors): m_device{device}, m_type{type}, m_capacity{numDescriptors} {
            D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
            heapDesc.NumDescriptors = numDescriptors;
            heapDesc.Type = type;
            //! TODO: [CONSPECT] SRVs and Samplers are indexed by descrip[tors, hence why shader-visible
            heapDesc.Flags = (m_type ==  D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV || m_type == D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER) ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE: D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            m_heap = m_device->CreateDescriptorHeap(heapDesc);
            m_descriptorSize = m_device->GetDescriptorHandleIncrementSize(m_type);
            m_nextFreeCPUHandle = m_heap->GetCPUDescriptorHandleForHeapStart();
            m_valid = m_heap;
        }

        D3D12_CPU_DESCRIPTOR_HANDLE DX12DescriptorHeap::GetNextCPUDescriptorHandle() const {
            if (!m_freeHandles.empty()) {
                const D3D12_CPU_DESCRIPTOR_HANDLE handle = m_freeHandles.back();
                m_freeHandles.pop_back();
                return handle;
            }
            if (m_used == m_capacity) {
                SRHI_LOG(Error, "Descriptor heap is full at {} slots!", m_capacity);
                return {};
            }
            ++m_used;
            D3D12_CPU_DESCRIPTOR_HANDLE copy = m_nextFreeCPUHandle;
            m_nextFreeCPUHandle.ptr += m_descriptorSize;
            return copy;
        }

        void DX12DescriptorHeap::Free(D3D12_CPU_DESCRIPTOR_HANDLE handle) const {
            if (handle.ptr != 0) { m_freeHandles.push_back(handle); }
        }
    } // DX12
} // Shift