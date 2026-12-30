//
// Created by ade0n on 11/28/2026.
//
#include "DX12Device.hpp"
#include "Utility/DX12UtilCore.hpp"

#include <format>


namespace Shift::DX12 {
    namespace {
        void CALLBACK DebugMessageCallback(D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID id, LPCSTR description, void*) {
            EValidationSeverity shiftSeverity = EValidationSeverity::Info;
            if (severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
                shiftSeverity = EValidationSeverity::Error;
            } else if (severity == D3D12_MESSAGE_SEVERITY_WARNING) {
                shiftSeverity = EValidationSeverity::Warning;
            }
            ReportValidationMessage(shiftSeverity, std::format("[#{}] {}", static_cast<int>(id), description));
        }
    }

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

        //! Without this the debug layer only writes to the debugger's output window
        ComPtr<ID3D12InfoQueue1> infoQueue;
        if (debugController && SUCCEEDED(m_device.As(&infoQueue))) {
            DWORD cookie = 0;
            if (FAILED(infoQueue->RegisterMessageCallback(DebugMessageCallback, D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &cookie))) {
                SRHI_LOG(Warning, "Failed to register the D3D12 debug message callback");
            }
        }

        D3D12MA::ALLOCATOR_DESC allocatorDesc = {};
        allocatorDesc.pDevice = m_device.Get();
        allocatorDesc.pAdapter = m_hwAdapter.Get();
        allocatorDesc.Flags = D3D12MA_RECOMMENDED_ALLOCATOR_FLAGS;
        if (FAILED(D3D12MA::CreateAllocator(&allocatorDesc, &m_allocator))) {
            SRHI_LOG(Critical, "Failed to create D3D12MAAllocator!");
            return;
        }

        D3D12_COMMAND_QUEUE_DESC qDesc{};
        qDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
        qDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
        if (FAILED(m_device->CreateCommandQueue(&qDesc, IID_PPV_ARGS(&m_graphicsQueue)))) {
            SRHI_LOG(Critical, "Failed to create direct D3D12CommandQueue!");
            return;
        }
        qDesc.Type = D3D12_COMMAND_LIST_TYPE_COMPUTE;
        if (FAILED(m_device->CreateCommandQueue(&qDesc, IID_PPV_ARGS(&m_computeQueue)))) {
            SRHI_LOG(Critical, "Failed to create compute D3D12CommandQueue!");
            return;
        }
        qDesc.Type = D3D12_COMMAND_LIST_TYPE_COPY;
        if (FAILED(m_device->CreateCommandQueue(&qDesc, IID_PPV_ARGS(&m_copyQueue)))) {
            SRHI_LOG(Critical, "Failed to create copy D3D12CommandQueue!");
            return;
        }

        RHILimits& limits = m_caps.limits;
        limits.maxTextureDimension1D        = D3D12_REQ_TEXTURE1D_U_DIMENSION;              // 16384
        limits.maxTextureDimension2D        = D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;         // 16384
        limits.maxTextureDimension3D        = D3D12_REQ_TEXTURE3D_U_V_OR_W_DIMENSION;       // 2048
        limits.maxTextureArrayLayers        = D3D12_REQ_TEXTURE2D_ARRAY_AXIS_DIMENSION;     // 2048
        limits.maxVertexAttributes          = D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT; // 32
        limits.maxPushConstantsSize         = D3D12_MAX_ROOT_COST * sizeof(uint32_t);       // 256, the whole root signature
        limits.textureCopyRowPitchAlignment = D3D12_TEXTURE_DATA_PITCH_ALIGNMENT;           // 256
        limits.maxSamplerAnisotropy         = D3D12_MAX_MAXANISOTROPY;                      // 16
        limits.maxColorAttachments          = D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT;       // 8
        for (uint32_t& count : limits.maxComputeWorkGroupCount) {
          count = D3D12_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;                      // 65535
        }
        limits.maxComputeWorkGroupSize[0]   = D3D12_CS_THREAD_GROUP_MAX_X;                  // 1024
        limits.maxComputeWorkGroupSize[1]   = D3D12_CS_THREAD_GROUP_MAX_Y;                  // 1024
        limits.maxComputeWorkGroupSize[2]   = D3D12_CS_THREAD_GROUP_MAX_Z;                  // 64
        limits.maxComputeSharedMemorySize   = D3D12_CS_TGSM_REGISTER_COUNT * sizeof(uint32_t); // 32768
        //! All is included - root CBVs/desc tables, etc, so I put it at 128 of the max 256 bytes.
        limits.maxPushConstantsSize = 128;

        m_rtvHeap = DX12DescriptorHeap{ this, D3D12_DESCRIPTOR_HEAP_TYPE_RTV, MAX_RTV_DESCRIPTORS};
        m_dsvHeap = DX12DescriptorHeap{ this, D3D12_DESCRIPTOR_HEAP_TYPE_DSV, MAX_DSV_DESCRIPTORS};
        m_cbvHeap = DX12DescriptorHeap{ this, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, D3D12_MAX_SHADER_VISIBLE_DESCRIPTOR_HEAP_SIZE_TIER_1};
        m_samplerHeap = DX12DescriptorHeap{ this, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, D3D12_MAX_SHADER_VISIBLE_SAMPLER_HEAP_SIZE};

        m_valid = true;
    }

    ComPtr<D3D12MA::Allocation> Device::CreateResource(const D3D12MA::ALLOCATION_DESC& allocDesc, const D3D12_RESOURCE_DESC1 *pDesc,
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

    ComPtr<ID3D12GraphicsCommandList7> Device::CreateCommandList(D3D12_COMMAND_LIST_TYPE type, D3D12_COMMAND_LIST_FLAGS flags) const {
        ComPtr<ID3D12GraphicsCommandList7> list;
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

    ComPtr<ID3D12RootSignature> Device::CreateRootSignature(const D3D12_VERSIONED_ROOT_SIGNATURE_DESC &desc) const {
        ComPtr<ID3DBlob> blob, error;
        if (FAILED(D3D12SerializeVersionedRootSignature(&desc, &blob, &error))) {
            SRHI_LOG(Error, "Failed to serialize versioned root signature {}!", error ? static_cast<const char*>(error->GetBufferPointer()) : "no error message");
            return {};
        }
        ComPtr<ID3D12RootSignature> sig;
        if (FAILED(m_device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&sig)))) {
            SRHI_LOG(Error, "Failed to create root signature!");
            return {};
        }
        return sig;
    }

    ComPtr<ID3D12PipelineState> Device::CreateGraphicsPipelineState(const D3D12_GRAPHICS_PIPELINE_STATE_DESC &desc) const {
        ComPtr<ID3D12PipelineState> pso;
        if (FAILED(m_device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso)))) {
            SRHI_LOG(Error, "Failed to create graphics pso!");
            return {};
        }
        return pso;
    }

    ComPtr<ID3D12PipelineState> Device::CreateComputePipelineState(const D3D12_COMPUTE_PIPELINE_STATE_DESC &desc) const {
        ComPtr<ID3D12PipelineState> pso;
        //! TODO: Code reuse
        if (FAILED(m_device->CreateComputePipelineState(&desc, IID_PPV_ARGS(&pso)))) {
            SRHI_LOG(Error, "Failed to create graphics pso!");
            return {};
        }
        return pso;
    }


    D3D12_CPU_DESCRIPTOR_HANDLE Device::CreateRenderTargetView(ID3D12Resource *pResource, D3D12_RENDER_TARGET_VIEW_DESC *pDesc) const {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_rtvHeap.GetNextCPUDescriptorHandle();
        m_device->CreateRenderTargetView(pResource, pDesc, handle);
        return handle;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE Device::CreateShaderResourceView(ID3D12Resource *pResource, D3D12_SHADER_RESOURCE_VIEW_DESC *pDesc) const {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_cbvHeap.GetNextCPUDescriptorHandle();
        m_device->CreateShaderResourceView(pResource, pDesc, handle);
        return handle;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE Device::CreateDepthStencilView(ID3D12Resource *pResource, D3D12_DEPTH_STENCIL_VIEW_DESC *pDesc) const {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_dsvHeap.GetNextCPUDescriptorHandle();
        m_device->CreateDepthStencilView(pResource, pDesc, handle);
        return handle;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE Device::CreateSampler(D3D12_SAMPLER_DESC *pDesc) const {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = m_samplerHeap.GetNextCPUDescriptorHandle();
        m_device->CreateSampler(pDesc, handle);
        return handle;
    }

    void Device::FreeRenderTargetView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const {
        m_rtvHeap.Free(handle);
    }

    void Device::FreeShaderResourceView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const {
        m_cbvHeap.Free(handle);
    }

    void Device::FreeDepthStencilView(D3D12_CPU_DESCRIPTOR_HANDLE handle) const {
        m_dsvHeap.Free(handle);
    }

    void Device::FreeSampler(D3D12_CPU_DESCRIPTOR_HANDLE handle) const {
        m_samplerHeap.Free(handle);
    }

} // Shift::DX12
