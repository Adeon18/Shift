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


    //! Pipeline state
    DXGI_FORMAT ShiftToDX12VertexFormat(EVertexAttributeFormat format);
    D3D12_INPUT_CLASSIFICATION ShiftToDX12VertexInputRate(EVertexInputRate rate);

    //! The PSO takes only the type, the exact topology is set on the command list
    D3D12_PRIMITIVE_TOPOLOGY_TYPE ShiftToDX12PrimitiveTopologyType(EPrimitiveTopology topology);
    D3D12_PRIMITIVE_TOPOLOGY ShiftToDX12PrimitiveTopology(EPrimitiveTopology topology);

    D3D12_FILL_MODE ShiftToDX12PolygonMode(EPolygonMode mode);
    D3D12_CULL_MODE ShiftToDX12CullMode(ECullMode mode);
    //! For FrontCounterClockwise
    BOOL ShiftToDX12WindingOrder(EWindingOrder order);

    UINT8 ShiftToDX12ColorWriteMask(EColorWriteMask mask);
    D3D12_BLEND ShiftToDX12BlendFactor(EBlendFactor factor);
    //! SrcBlendAlpha/DestBlendAlpha reject the _COLOR factors, Vulkan reads them as alpha there
    D3D12_BLEND ShiftToDX12AlphaBlendFactor(EBlendFactor factor);
    D3D12_BLEND_OP ShiftToDX12BlendOperation(EBlendOperation operation);
    D3D12_LOGIC_OP ShiftToDX12LogicalOperation(PipelineDescriptor::ColorBlendConfig::ELogicalOperation operation);

    D3D12_COMPARISON_FUNC ShiftToDX12CompareOperation(ECompareOperation compareOp);
    D3D12_STENCIL_OP ShiftToDX12StencilOp(EStencilOp op);


    //! Root signature
    //! D3D12 takes one stage or ALL, so any combination becomes ALL
    D3D12_SHADER_VISIBILITY ShiftToDX12BindingVisibility(EBindingVisibility visibility);
    //! A read-only storage buffer is an SRV, a writable one a UAV
    D3D12_DESCRIPTOR_RANGE_TYPE ShiftToDX12BindingType(EBindingType bindingType, bool writable);

    //! Pipeline
    D3D12_RASTERIZER_DESC ShiftToDX12RasterizerState(const PipelineDescriptor::RasterizerStateDesc& desc);

    D3D12_BLEND_DESC ShiftToDX12ColorBlendConfig(const PipelineDescriptor::ColorBlendConfig& config);

    D3D12_DEPTH_STENCIL_DESC ShiftToDX12DepthStencilConfig(const PipelineDescriptor::DepthStencilConfig& config);
}

#endif //SHIFT_DX12UTILRHI_HPP