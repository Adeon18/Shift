//
// Created by ade0n on 12/17/2026.
//

#ifndef SHIFT_DX12UTILRHI_HPP
#define SHIFT_DX12UTILRHI_HPP


#include "../DX12Include.hpp"

#include "Graphics/RHI/Common/Texture.hpp"
#include "Graphics/RHI/Common/TextureFormat.hpp"
#include "Graphics/RHI/Common/Sampler.hpp"
#include "Graphics/RHI/Common/Pipeline.hpp"
#include "Graphics/RHI/Common/RenderPass.hpp"
#include "Graphics/RHI/Common/CommandBuffer.hpp"
#include "Graphics/RHI/Common/Sync.hpp"


namespace Shift::DX12 {
    class Texture;
}

namespace Shift::DX12::Util {
    DXGI_FORMAT ShiftToDX12TextureFormat(ETextureFormat format);


    D3D12_BARRIER_LAYOUT ShiftToDX12ResourceLayout(EResourceLayout layout);


    D3D12_RESOURCE_FLAGS DX12ToShiftResourceFlags(ETextureUsageFlags usage);


    D3D12_RESOURCE_DIMENSION DX12ToShiftTextureType(ETextureType type);

    //! Barriers, D3D12 -> Shift. Lossy where D3D12 is coarser
    EPipelineStageFlags DX12ToShiftPipelineStageFlags(D3D12_BARRIER_SYNC sync);
    EAccessFlags DX12ToShiftAccessFlags(D3D12_BARRIER_ACCESS access);
    //! COMMON and PRESENT are both 0, so this returns General for both
    EResourceLayout DX12ToShiftResourceLayout(D3D12_BARRIER_LAYOUT layout);


    //! Barriers, Shift -> D3D12. TopOfPipe/BottomOfPipe mean opposite things on the two sides, hence Before/After
    D3D12_BARRIER_SYNC ShiftToDX12SyncBefore(EPipelineStageFlags stages);
    D3D12_BARRIER_SYNC ShiftToDX12SyncAfter(EPipelineStageFlags stages);

    //! NoneBit -> NO_ACCESS (not COMMON, which is 0 and means "anything the layout allows")
    D3D12_BARRIER_ACCESS ShiftToDX12BarrierAccess(EAccessFlags access);

    D3D12_BARRIER_SUBRESOURCE_RANGE ShiftToDX12SubresourceRange(const TextureSubresourceRange& range);

    //! D3D12CalcSubresource without d3dx12.h. Base subresource of the range, one plane
    UINT CalcSubresource(const Texture& texture, const TextureSubresourceRange& range);


    //! Not a static_cast like Vulkan: D3D12 orders them DISCARD, PRESERVE, CLEAR
    D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE ShiftToDX12AttachmentLoadOperation(EAttachmentLoadOperation operation);
    D3D12_RENDER_PASS_ENDING_ACCESS_TYPE ShiftToDX12AttachmentStoreOperation(EAttachmentStoreOperation operation);


    //! One mip, as a target has one size. Layers are array slices (cubemap faces too), or depth slices for 3D
    D3D12_RENDER_TARGET_VIEW_DESC MakeRTVDesc(const TextureDescriptor& desc, uint32_t mip = 0, uint32_t firstLayer = 0, uint32_t layerCount = 1);
    //! No 3D depth views in D3D12
    D3D12_DEPTH_STENCIL_VIEW_DESC MakeDSVDesc(const TextureDescriptor& desc, uint32_t mip = 0, uint32_t firstLayer = 0, uint32_t layerCount = 1);



}

#endif //SHIFT_DX12UTILRHI_HPP