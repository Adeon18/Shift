#include "DX12Texture.hpp"

#include "../Common/NotImplemented.hpp"
#include "Utility/DX12UtilRHI.hpp"


namespace Shift::DX12 {


    Texture::Texture(const Device* device, const TextureDescriptor& textureDesc): m_device{device}, m_textureDesc{textureDesc} {
        D3D12MA::ALLOCATION_DESC allocDesc{};
        allocDesc.HeapType = D3D12_HEAP_TYPE_DEFAULT; // same as in vk

        D3D12_RESOURCE_DESC1 resourceDesc{};
        resourceDesc.Dimension = Util::DX12ToShiftTextureType(m_textureDesc.textureType);
        resourceDesc.Width = m_textureDesc.width;
        resourceDesc.Height = m_textureDesc.height;
        resourceDesc.DepthOrArraySize = (m_textureDesc.textureType == ETextureType::Texture3D) ? m_textureDesc.depth : m_textureDesc.levels;
        resourceDesc.MipLevels = m_textureDesc.mips;
        resourceDesc.Format = Util::ShiftToDX12TextureFormat(m_textureDesc.format);
        resourceDesc.SampleDesc.Count = 1;
        resourceDesc.SampleDesc.Quality = 0;
        // resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        resourceDesc.Flags = Util::DX12ToShiftResourceFlags(m_textureDesc.usageFlags);

        m_texture = m_device->CreateResource(allocDesc, &resourceDesc, D3D12_BARRIER_LAYOUT_UNDEFINED);

        //! TODO: THIS PIECE OF ASS IS STOOPIUD
        if (Any(m_textureDesc.usageFlags & ETextureUsageFlags::ColorAttachment)) {
            D3D12_RENDER_TARGET_VIEW_DESC rtvDesc = Util::MakeRTVDesc(m_textureDesc);
            m_rtvOrDsv = m_device->CreateRenderTargetView(m_texture->GetResource(), &rtvDesc);
        } else if (Any(m_textureDesc.usageFlags & ETextureUsageFlags::DepthStencilAttachment)) {
            D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = Util::MakeDSVDesc(m_textureDesc);
            m_rtvOrDsv = m_device->CreateDepthStencilView(m_texture->GetResource(), &dsvDesc);
        }

        m_valid = (m_texture);
    }

    bool Texture::IsValid() const { return m_valid; }
    uint32_t Texture::GetWidth() const { return m_textureDesc.width; }
    uint32_t Texture::GetHeight() const { return m_textureDesc.height; }
    uint32_t Texture::GetDepth() const { return m_textureDesc.depth; }
    uint32_t Texture::GetMipCount() const { return m_textureDesc.mips; }
    uint32_t Texture::GetLevels() const { return m_textureDesc.levels; }
    ETextureFormat Texture::GetFormat() const { return m_textureDesc.format; }
    ETextureType Texture::GetType() const { return m_textureDesc.textureType; }
    ETextureAspect Texture::GetAspect() const { return m_textureDesc.textureAspect; }
    ETextureUsageFlags Texture::GetUsageFlags() const { return m_textureDesc.usageFlags; }

    TextureSyncState& Texture::GetSyncStateMutable() { return m_syncState; }
    const TextureSyncState& Texture::GetSyncState() const { return m_syncState; }

    Texture::~Texture() {
        if (Any(m_textureDesc.usageFlags & ETextureUsageFlags::ColorAttachment)) {
            //! TODO: [Architecture] ts is ass??
            m_device->FreeRenderTargetView(m_rtvOrDsv);
        } else if (Any(m_textureDesc.usageFlags & ETextureUsageFlags::DepthStencilAttachment)) {
            m_device->FreeDepthStencilView(m_rtvOrDsv);
        }
    }
} // Shift::DX12
