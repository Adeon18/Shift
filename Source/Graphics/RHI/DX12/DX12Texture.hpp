#ifndef SHIFT_DX12TEXTURE_HPP
#define SHIFT_DX12TEXTURE_HPP

#include <cstdint>

#include "DX12Device.hpp"
#include "../Common/Texture.hpp"
#include "../Common/Sync.hpp"

namespace Shift::DX12 {
    class Texture {
        friend DX12::CommandBuffer;
    public:
        Texture(const Device* device, const TextureDescriptor& textureDesc);

        [[nodiscard]] bool IsValid() const;
        [[nodiscard]] uint32_t GetWidth() const;
        [[nodiscard]] uint32_t GetHeight() const;
        [[nodiscard]] uint32_t GetDepth() const;
        [[nodiscard]] uint32_t GetMipCount() const;
        [[nodiscard]] uint32_t GetLevels() const;
        [[nodiscard]] ETextureFormat GetFormat() const;
        [[nodiscard]] ETextureType GetType() const;
        [[nodiscard]] ETextureAspect GetAspect() const;
        [[nodiscard]] ETextureUsageFlags GetUsageFlags() const;

        [[nodiscard]] TextureSyncState& GetSyncStateMutable();
        [[nodiscard]] const TextureSyncState& GetSyncState() const;

        ~Texture();
    private:
        [[nodiscard]] ID3D12Resource* DX_GetResource() const { return m_texture->GetResource(); }
        [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE DX_GetRtvOrDsvCpuHandle() const { return m_rtvOrDsv; }
        // [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE DX_GetSRVHandle() const { return m_srv; }

        const Device* m_device;
        ComPtr<D3D12MA::Allocation> m_texture = nullptr;
        TextureDescriptor m_textureDesc;
        TextureSyncState m_syncState;

        D3D12_CPU_DESCRIPTOR_HANDLE m_rtvOrDsv;
        // D3D12_CPU_DESCRIPTOR_HANDLE m_srv;

        bool m_valid = false;
    };

    ASSERT_INTERFACE(ITexture, Texture);
} // Shift::DX12

#endif //SHIFT_DX12TEXTURE_HPP
