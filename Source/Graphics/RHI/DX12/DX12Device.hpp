#ifndef SHIFT_DX12DEVICE_HPP
#define SHIFT_DX12DEVICE_HPP

#include <span>

#include "DX12Include.hpp"
#include "Assistants/DX12DescriptorHeap.hpp"
#include "../Common/Memory.hpp"
#include "../Common/Capabilities.hpp"
#include "Graphics/RHI/Common/Log.hpp"

namespace Shift::DX12 {
    class DX12DescriptorHeap;

    class Device {
    public:
        Device();

        ComPtr<D3D12MA::Allocation> CreateResource(const D3D12MA::ALLOCATION_DESC& allocDesc, const D3D12_RESOURCE_DESC1 *pDesc, D3D12_BARRIER_LAYOUT initialLayout) const;
        ComPtr<IDXGISwapChain> CreateSwapchain(ID3D12CommandQueue* pQueue, HWND hwnd, DXGI_SWAP_CHAIN_DESC1 swapDesc) const;
        ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(const D3D12_DESCRIPTOR_HEAP_DESC &heapDesc) const;
        ComPtr<ID3D12CommandAllocator> CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE type) const;
        //! I use the CreateCommandList1 as it is cleaner
        ComPtr<ID3D12GraphicsCommandList7> CreateCommandList(D3D12_COMMAND_LIST_TYPE type, D3D12_COMMAND_LIST_FLAGS flags) const;
        ComPtr<ID3D12Fence> CreateFence(uint32_t initValue, D3D12_FENCE_FLAGS flags) const;
        ComPtr<ID3D12RootSignature> CreateRootSignature(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC& desc) const;
        ComPtr<ID3D12PipelineState> CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc) const;
        ComPtr<ID3D12PipelineState> CreateComputePipelineState(const D3D12_COMPUTE_PIPELINE_STATE_DESC& desc) const;

        [[nodiscard]] const RHICapabilities& GetCapabilities() const {return m_caps;}
        [[nodiscard]] uint32_t GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE type) const { return m_device->GetDescriptorHandleIncrementSize(type); }

        D3D12_CPU_DESCRIPTOR_HANDLE CreateRenderTargetView(ID3D12Resource* pResource, D3D12_RENDER_TARGET_VIEW_DESC* pDesc) const;
        D3D12_CPU_DESCRIPTOR_HANDLE CreateShaderResourceView(ID3D12Resource* pResource, D3D12_SHADER_RESOURCE_VIEW_DESC* pDesc) const;
        D3D12_CPU_DESCRIPTOR_HANDLE CreateDepthStencilView(ID3D12Resource* pResource, D3D12_DEPTH_STENCIL_VIEW_DESC* pDesc) const;
        D3D12_CPU_DESCRIPTOR_HANDLE CreateSampler(D3D12_SAMPLER_DESC* pDesc) const;

        [[nodiscard]] ID3D12DescriptorHeap* GetSRVHeap() const { return m_cbvHeap.m_heap.Get(); }
        [[nodiscard]] ID3D12DescriptorHeap* GetSamplerHeap() const { return m_samplerHeap.m_heap.Get(); }

        void FreeRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;
        void FreeShaderResourceView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;
        void FreeDepthStencilView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;
        void FreeSampler(D3D12_CPU_DESCRIPTOR_HANDLE handle) const;


        [[nodiscard]] ID3D12CommandQueue* GetGraphicsQueue() const { return m_graphicsQueue.Get(); }
        [[nodiscard]] ID3D12CommandQueue* GetCopyQueue() const { return m_copyQueue.Get(); }
        [[nodiscard]] ID3D12CommandQueue* GetComputeQueue() const { return m_computeQueue.Get(); }

        ~Device() = default;
    private:
        ComPtr<IDXGIFactory6> m_factory;
        ComPtr<IDXGIAdapter3> m_hwAdapter;
        ComPtr<ID3D12Device10> m_device;
        ComPtr<D3D12MA::Allocator> m_allocator;

        ComPtr<ID3D12CommandQueue> m_graphicsQueue;
        ComPtr<ID3D12CommandQueue> m_computeQueue;
        ComPtr<ID3D12CommandQueue> m_copyQueue;

        RHICapabilities m_caps;

        DX12DescriptorHeap m_rtvHeap;
        DX12DescriptorHeap m_samplerHeap;
        DX12DescriptorHeap m_dsvHeap;
        DX12DescriptorHeap m_cbvHeap;


        bool m_valid = false;
    };
} // Shift::DX12

#endif //SHIFT_DX12DEVICE_HPP
