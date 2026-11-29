//
// Created by ade0n on 11/28/2026.
//
#include "DX12Device.hpp"
#include "Utility/DX12UtilCore.hpp"

#include "Graphics/RHI/Common/Log.hpp"

namespace Shift::DX12 {
    Device::Device() {
        uint32_t dxgiFactoryFlags = 0;

        ComPtr<ID3D12Debug> debugController;
        if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugController)))) {
            debugController->EnableDebugLayer();

            // Enable additional debug layers.
            dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
        }

        if (FAILED(CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&m_factory)))) {
            SRHI_LOG(Critical, "Failed to create DXGIFactory!");
            return;
        }

        m_hwAdapter = Util::GetHardwareAdapter(m_factory.Get());
        if (!m_hwAdapter) {
            SRHI_LOG(Critical, "No suitable D3D12 adapter");
            return;
        }

        if (FAILED(D3D12CreateDevice(m_hwAdapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&m_device)))) {
            SRHI_LOG(Critical, "Failed to create D3D12Device!");
            return;
        }

        D3D12MA::ALLOCATOR_DESC allocatorDesc = {};
        allocatorDesc.pDevice = m_device.Get();
        allocatorDesc.pAdapter = m_hwAdapter.Get();
        allocatorDesc.Flags = D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS;
        if (FAILED(D3D12MA::CreateAllocator(&allocatorDesc, &m_allocator))) {
            SRHI_LOG(Critical, "Failed to create D3D12MAAllocator!");
            return;
        }

        m_valid = true;
    }

    ComPtr<D3D12MA::Allocation> Device::CreateCommittedResource(const D3D12MA::ALLOCATION_DESC& allocDesc, const D3D12_RESOURCE_DESC1 *pDesc,
        D3D12_BARRIER_LAYOUT initialLayout) const {

        ComPtr<D3D12MA::Allocation> alloc;
        //! TODO: [CONSPECT] : 3 is the enhanced barrier version
        //! [FEATURE] allow optimized clear
        if (FAILED(m_allocator->CreateResource3(&allocDesc, pDesc, initialLayout, nullptr, 0, nullptr, &alloc, IID_NULL, nullptr))) {
            SRHI_LOG(Error, "Failed to create D3D12CommittedResource!");
            return {};
        }
        return alloc;
    }

    ComPtr<IDXGISwapChain> Device::CreateSwapchain(ID3D12CommandQueue *pQueue, HWND hwnd, DXGI_SWAP_CHAIN_DESC1 swapDesc) const {
        ComPtr<IDXGISwapChain1> alloc;
        if (FAILED(m_factory->CreateSwapChainForHwnd(pQueue, hwnd, &swapDesc, nullptr, nullptr, &alloc))) {
            SRHI_LOG(Error, "Failed to create D3D12Swapchain1!");
            return {};
        }
        return alloc;
    }

    ComPtr<ID3D12DescriptorHeap> Device::CreateDescriptorHeap(const D3D12_DESCRIPTOR_HEAP_DESC &heapDesc) const {
        ComPtr<ID3D12DescriptorHeap> alloc;
        if (FAILED(m_device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&alloc)))) {
            SRHI_LOG(Error, "Failed to create D3D12DescriptorHeap!");
            return {};
        }
        return alloc;
    }

    ComPtr<ID3D12CommandAllocator> Device::CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE type) const {
        ComPtr<ID3D12CommandAllocator> alloc;
        if (FAILED(m_device->CreateCommandAllocator(type, IID_PPV_ARGS(&alloc)))) {
            SRHI_LOG(Error, "Failed to create D3D12CommandAllocator!");
            return {};
        }
        return alloc;
    }

    ComPtr<ID3D12CommandList> Device::CreateCommandList(D3D12_COMMAND_LIST_TYPE type, D3D12_COMMAND_LIST_FLAGS flags) const {
        ComPtr<ID3D12CommandList> list;
        if (FAILED(m_device->CreateCommandList1(0, type, flags, IID_PPV_ARGS(&list)))) {
            SRHI_LOG(Error, "Failed to create D3D12CommandList!");
            return {};
        }
        return list;
    }

    ComPtr<ID3D12Fence> Device::CreateFence(uint32_t initValue, D3D12_FENCE_FLAGS flags) const {
        ComPtr<ID3D12Fence> fence;
        if (FAILED(m_device->CreateFence(initValue, flags, IID_PPV_ARGS(&fence)))) {
            SRHI_LOG(Error, "Failed to create D3D12Fence!");
            return {};
        }
        return fence;
    }
} // Shift::DX12
