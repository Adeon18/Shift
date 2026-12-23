#include "DX12Buffer.hpp"

namespace Shift::DX12 {

    D3D12_HEAP_TYPE BufferTypeToHeapType(EBufferType type) {
        switch (type) {
            case EBufferType::Index:
            case EBufferType::Vertex:
            case EBufferType::Storage:
            case EBufferType::Indirect:
                return D3D12_HEAP_TYPE_DEFAULT;
            case EBufferType::Uniform: //! TODO: [CONSPECT]: Uniform can use ReBar via GPU upload heap
            case EBufferType::Staging:
                return D3D12_HEAP_TYPE_UPLOAD;
            case EBufferType::Readback:
                return D3D12_HEAP_TYPE_READBACK;
            default:
                return D3D12_HEAP_TYPE_DEFAULT;
        }
    }

    Buffer::Buffer(const Device* device, const BufferDescriptor& desc): m_device{device}, m_descriptor{desc} {
        D3D12MA::ALLOCATION_DESC allocDesc{};
        allocDesc.HeapType = BufferTypeToHeapType(desc.type);

        D3D12_RESOURCE_DESC1 resourceDesc = {};
        resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        resourceDesc.Alignment = 0;
        resourceDesc.Width = desc.size;
        resourceDesc.Height = 1;
        resourceDesc.DepthOrArraySize = 1;
        resourceDesc.MipLevels = 1;
        resourceDesc.Format = DXGI_FORMAT_UNKNOWN;
        resourceDesc.SampleDesc.Count = 1;
        resourceDesc.SampleDesc.Quality = 0;
        resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        resourceDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

        m_allocation = m_device->CreateResource(allocDesc, &resourceDesc, D3D12_BARRIER_LAYOUT_UNDEFINED);
        m_valid = (m_allocation);
        //! Persistently map, like we do in vk
        if (m_valid && allocDesc.HeapType != D3D12_HEAP_TYPE_DEFAULT) {
            m_mapped = Map();
        }
    }

    bool Buffer::IsValid() const { return m_valid; }
    uint64_t Buffer::GetSize() const { return m_descriptor.size; }
    const char* Buffer::GetName() const { SRHI_NOT_IMPLEMENTED(); }
    bool Buffer::IsShaderAddressable() const { return m_descriptor.isShaderAddressable && m_valid; }
    uint64_t Buffer::GetShaderRef(uint64_t byteOffset) const { SRHI_NOT_IMPLEMENTED(); }

    void* Buffer::GetMapped() { return m_mapped; }
    void* Buffer::Map() {
        HRESULT hr;
        //! TODO: [FEATURE/OPTIMIZATION] This map can be better optimized with ranges
        if (m_descriptor.type == EBufferType::Staging || m_descriptor.type == EBufferType::Uniform) {
            D3D12_RANGE readRange = {0, 0};   //! We are not reading anything, only writing
            hr = m_allocation->GetResource()->Map(0, &readRange, &m_mapped);
        } else { //! readback
            //! nullptr == might read all of it
            hr = m_allocation->GetResource()->Map(0, nullptr, &m_mapped);
        }
        if (FAILED(hr)) {
            SRHI_LOG(Error, "Failed to map buffer: {}", m_descriptor.name);
            return nullptr;
        }
        return m_mapped;
    }
    void Buffer::UnMap() {
        HRESULT hr;
        //! TODO: [FEATURE/OPTIMIZATION] This map can be better optimized with ranges
        if (m_descriptor.type == EBufferType::Staging || m_descriptor.type == EBufferType::Uniform) {
           m_allocation->GetResource()->Unmap(0, nullptr);
        } else { //! reaback
            D3D12_RANGE writeRange = {0, 0};
            m_allocation->GetResource()->Unmap(0, &writeRange);
        }
    }
    void Buffer::InvalidateForHostRead(uint64_t offset, uint64_t size) const {
        const uint64_t end = (size == UINT64_MAX) ? m_descriptor.size: offset + size;

        //! TODO: [CONSPECT]: There is no real invalidation in DX12 so we map the range of the memory to CPU, making it host readable, and then unmap it.
        const D3D12_RANGE readRange{offset, end};
        void* ignored = nullptr;
        if (FAILED(m_allocation->GetResource()->Map(0, &readRange, &ignored))) {
            SRHI_LOG(Error, "InvalidateForHostRead: Map failed on '{}'", m_descriptor.name);
            return;
        }
        const D3D12_RANGE nothingWritten{0, 0};
        return m_allocation->GetResource()->Unmap(0, &nothingWritten);
    }

    BufferSyncState& Buffer::GetSyncStateMutable() { return m_syncState; }
    const BufferSyncState& Buffer::GetSyncState() const { return m_syncState; }

    Buffer::~Buffer() = default;
} // Shift::DX12
