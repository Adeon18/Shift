#ifndef SHIFT_DX12DEVICE_HPP
#define SHIFT_DX12DEVICE_HPP

#include "DX12Include.hpp"
#include "../Common/Capabilities.hpp"
#include "Graphics/RHI/Common/Log.hpp"

namespace Shift::DX12 {
    class Device {
    public:
        Device();

        ComPtr<D3D12MA::Allocation> CreateCommittedResource(const D3D12MA::ALLOCATION_DESC& allocDesc, const D3D12_RESOURCE_DESC1 *pDesc, D3D12_BARRIER_LAYOUT initialLayout) const;
        ComPtr<IDXGISwapChain> CreateSwapchain(ID3D12CommandQueue* pQueue, HWND hwnd, DXGI_SWAP_CHAIN_DESC1 swapDesc) const;
        ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(const D3D12_DESCRIPTOR_HEAP_DESC &heapDesc) const;
        ComPtr<ID3D12CommandAllocator> CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE type) const;
        //! I use the CreateCommandList1 as it is cleaner
        ComPtr<ID3D12GraphicsCommandList7> CreateCommandList(D3D12_COMMAND_LIST_TYPE type, D3D12_COMMAND_LIST_FLAGS flags) const;
        ComPtr<ID3D12Fence> CreateFence(uint32_t initValue, D3D12_FENCE_FLAGS flags) const;

        [[nodiscard]] const RHICapabilities& GetCapabilities() const {return m_caps;}
    private:
        ComPtr<IDXGIFactory6> m_factory;
        ComPtr<IDXGIAdapter3> m_hwAdapter;
        ComPtr<ID3D12Device10> m_device;
        ComPtr<D3D12MA::Allocator> m_allocator;
        RHICapabilities m_caps;

        bool m_valid = false;
    };
} // Shift::DX12

#endif //SHIFT_DX12DEVICE_HPP
