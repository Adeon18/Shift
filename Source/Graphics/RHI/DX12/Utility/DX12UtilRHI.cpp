//
// Created by ade0n on 12/17/2026.
//
#include "DX12UtilRHI.hpp"
#include "../DX12Texture.hpp"

namespace Shift::DX12::Util {
    DXGI_FORMAT ShiftToDX12TextureFormat(ETextureFormat format) {
        switch (format) {
            //! Packed 16-bit (Vulkan names packed formats MSB->LSB, DXGI LSB->MSB, so be careful)
            case ETextureFormat::R5G6B5_UNORM_PACK16:       return DXGI_FORMAT_B5G6R5_UNORM;
            case ETextureFormat::A1R5G5B5_UNORM_PACK16:     return DXGI_FORMAT_B5G5R5A1_UNORM;

            //! 8-bit
            case ETextureFormat::R8_UNORM:                  return DXGI_FORMAT_R8_UNORM;
            case ETextureFormat::R8_SNORM:                  return DXGI_FORMAT_R8_SNORM;
            case ETextureFormat::R8_UINT:                   return DXGI_FORMAT_R8_UINT;
            case ETextureFormat::R8_SINT:                   return DXGI_FORMAT_R8_SINT;
            case ETextureFormat::R8G8_UNORM:                return DXGI_FORMAT_R8G8_UNORM;
            case ETextureFormat::R8G8_SNORM:                return DXGI_FORMAT_R8G8_SNORM;
            case ETextureFormat::R8G8_UINT:                 return DXGI_FORMAT_R8G8_UINT;
            case ETextureFormat::R8G8_SINT:                 return DXGI_FORMAT_R8G8_SINT;
            case ETextureFormat::R8G8B8A8_UNORM:
            case ETextureFormat::A8B8G8R8_UNORM_PACK32:     return DXGI_FORMAT_R8G8B8A8_UNORM;
            case ETextureFormat::R8G8B8A8_SNORM:
            case ETextureFormat::A8B8G8R8_SNORM_PACK32:     return DXGI_FORMAT_R8G8B8A8_SNORM;
            case ETextureFormat::R8G8B8A8_UINT:
            case ETextureFormat::A8B8G8R8_UINT_PACK32:      return DXGI_FORMAT_R8G8B8A8_UINT;
            case ETextureFormat::R8G8B8A8_SINT:
            case ETextureFormat::A8B8G8R8_SINT_PACK32:      return DXGI_FORMAT_R8G8B8A8_SINT;
            case ETextureFormat::R8G8B8A8_SRGB:
            case ETextureFormat::A8B8G8R8_SRGB_PACK32:      return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
            case ETextureFormat::B8G8R8A8_UNORM:            return DXGI_FORMAT_B8G8R8A8_UNORM;
            case ETextureFormat::B8G8R8A8_SRGB:             return DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;

            //! 10:10:10:2
            case ETextureFormat::A2B10G10R10_UNORM_PACK32:  return DXGI_FORMAT_R10G10B10A2_UNORM;
            case ETextureFormat::A2B10G10R10_UINT_PACK32:   return DXGI_FORMAT_R10G10B10A2_UINT;

            //! 16-bit
            case ETextureFormat::R16_UNORM:                 return DXGI_FORMAT_R16_UNORM;
            case ETextureFormat::R16_SNORM:                 return DXGI_FORMAT_R16_SNORM;
            case ETextureFormat::R16_UINT:                  return DXGI_FORMAT_R16_UINT;
            case ETextureFormat::R16_SINT:                  return DXGI_FORMAT_R16_SINT;
            case ETextureFormat::R16_SFLOAT:                return DXGI_FORMAT_R16_FLOAT;
            case ETextureFormat::R16G16_UNORM:              return DXGI_FORMAT_R16G16_UNORM;
            case ETextureFormat::R16G16_SNORM:              return DXGI_FORMAT_R16G16_SNORM;
            case ETextureFormat::R16G16_UINT:               return DXGI_FORMAT_R16G16_UINT;
            case ETextureFormat::R16G16_SINT:               return DXGI_FORMAT_R16G16_SINT;
            case ETextureFormat::R16G16_SFLOAT:             return DXGI_FORMAT_R16G16_FLOAT;
            case ETextureFormat::R16G16B16A16_UNORM:        return DXGI_FORMAT_R16G16B16A16_UNORM;
            case ETextureFormat::R16G16B16A16_SNORM:        return DXGI_FORMAT_R16G16B16A16_SNORM;
            case ETextureFormat::R16G16B16A16_UINT:         return DXGI_FORMAT_R16G16B16A16_UINT;
            case ETextureFormat::R16G16B16A16_SINT:         return DXGI_FORMAT_R16G16B16A16_SINT;
            case ETextureFormat::R16G16B16A16_SFLOAT:       return DXGI_FORMAT_R16G16B16A16_FLOAT;

            //! 32-bit
            case ETextureFormat::R32_UINT:                  return DXGI_FORMAT_R32_UINT;
            case ETextureFormat::R32_SINT:                  return DXGI_FORMAT_R32_SINT;
            case ETextureFormat::R32_SFLOAT:                return DXGI_FORMAT_R32_FLOAT;
            case ETextureFormat::R32G32_UINT:               return DXGI_FORMAT_R32G32_UINT;
            case ETextureFormat::R32G32_SINT:               return DXGI_FORMAT_R32G32_SINT;
            case ETextureFormat::R32G32_SFLOAT:             return DXGI_FORMAT_R32G32_FLOAT;
            case ETextureFormat::R32G32B32_UINT:            return DXGI_FORMAT_R32G32B32_UINT;
            case ETextureFormat::R32G32B32_SINT:            return DXGI_FORMAT_R32G32B32_SINT;
            case ETextureFormat::R32G32B32_SFLOAT:          return DXGI_FORMAT_R32G32B32_FLOAT;
            case ETextureFormat::R32G32B32A32_UINT:         return DXGI_FORMAT_R32G32B32A32_UINT;
            case ETextureFormat::R32G32B32A32_SINT:         return DXGI_FORMAT_R32G32B32A32_SINT;
            case ETextureFormat::R32G32B32A32_SFLOAT:       return DXGI_FORMAT_R32G32B32A32_FLOAT;

            //! Packed float
            case ETextureFormat::B10G11R11_UFLOAT_PACK32:   return DXGI_FORMAT_R11G11B10_FLOAT;
            case ETextureFormat::E5B9G9R9_UFLOAT_PACK32:    return DXGI_FORMAT_R9G9B9E5_SHAREDEXP;

            //! Depth/stencil
            case ETextureFormat::D16_UNORM:                 return DXGI_FORMAT_D16_UNORM;
            case ETextureFormat::D32_SFLOAT:                return DXGI_FORMAT_D32_FLOAT;
            case ETextureFormat::D24_UNORM_S8_UINT:         return DXGI_FORMAT_D24_UNORM_S8_UINT;
            case ETextureFormat::D32_SFLOAT_S8_UINT:        return DXGI_FORMAT_D32_FLOAT_S8X24_UINT;

            //! Block compressed (DXGI BC1 always carries 1-bit alpha)
            case ETextureFormat::BC1_RGB_UNORM_BLOCK:
            case ETextureFormat::BC1_RGBA_UNORM_BLOCK:      return DXGI_FORMAT_BC1_UNORM;
            case ETextureFormat::BC1_RGB_SRGB_BLOCK:
            case ETextureFormat::BC1_RGBA_SRGB_BLOCK:       return DXGI_FORMAT_BC1_UNORM_SRGB;
            case ETextureFormat::BC2_UNORM_BLOCK:           return DXGI_FORMAT_BC2_UNORM;
            case ETextureFormat::BC2_SRGB_BLOCK:            return DXGI_FORMAT_BC2_UNORM_SRGB;
            case ETextureFormat::BC3_UNORM_BLOCK:           return DXGI_FORMAT_BC3_UNORM;
            case ETextureFormat::BC3_SRGB_BLOCK:            return DXGI_FORMAT_BC3_UNORM_SRGB;
            case ETextureFormat::BC4_UNORM_BLOCK:           return DXGI_FORMAT_BC4_UNORM;
            case ETextureFormat::BC4_SNORM_BLOCK:           return DXGI_FORMAT_BC4_SNORM;
            case ETextureFormat::BC5_UNORM_BLOCK:           return DXGI_FORMAT_BC5_UNORM;
            case ETextureFormat::BC5_SNORM_BLOCK:           return DXGI_FORMAT_BC5_SNORM;
            case ETextureFormat::BC6H_UFLOAT_BLOCK:         return DXGI_FORMAT_BC6H_UF16;
            case ETextureFormat::BC6H_SFLOAT_BLOCK:         return DXGI_FORMAT_BC6H_SF16;
            case ETextureFormat::BC7_UNORM_BLOCK:           return DXGI_FORMAT_BC7_UNORM;
            case ETextureFormat::BC7_SRGB_BLOCK:            return DXGI_FORMAT_BC7_UNORM_SRGB;

            default:                                        return DXGI_FORMAT_UNKNOWN;
        }
    }

    D3D12_BARRIER_LAYOUT ShiftToDX12ResourceLayout(EResourceLayout layout) {
        switch (layout) {
            case EResourceLayout::Undefined:
                return D3D12_BARRIER_LAYOUT_UNDEFINED;
            case EResourceLayout::General:
                return D3D12_BARRIER_LAYOUT_COMMON;
            case EResourceLayout::ColorAttachmentOptimal:
                return D3D12_BARRIER_LAYOUT_RENDER_TARGET;
            case EResourceLayout::DepthStencilAttachmentOptimal:
                return D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE;
            case EResourceLayout::DepthStencilReadOnlyOptimal:
                return D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_READ;
            case EResourceLayout::ShaderReadOnlyOptimal:
                return D3D12_BARRIER_LAYOUT_SHADER_RESOURCE;
            case EResourceLayout::TransferSrcOptimal:
                return D3D12_BARRIER_LAYOUT_COPY_SOURCE;
            case EResourceLayout::TransferDstOptimal:
                return D3D12_BARRIER_LAYOUT_COPY_DEST;
            case EResourceLayout::Present:
                return D3D12_BARRIER_LAYOUT_PRESENT;
            case EResourceLayout::Preinitialized: //! No D3D12 equivalent (Vulkan host-written linear images)
            default:
                return D3D12_BARRIER_LAYOUT_COMMON;
        }
    }

    D3D12_RESOURCE_FLAGS DX12ToShiftResourceFlags(ETextureUsageFlags usage) {
        D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE;

        if (Any(usage & ETextureUsageFlags::ColorAttachment))
            flags |= D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
        if (Any(usage & ETextureUsageFlags::Storage))
            flags |= D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
        if (Any(usage & ETextureUsageFlags::DepthStencilAttachment)) {
            flags |= D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;
            //! TODO: [CONSPECT]: SRV is opt-out, as shader reads are on by default, and only legal to deny on depth-stencil resources
            //! as they can use more agressive compression then. Opting out somewhere else does not give any benefit so it is not allowed??
            if (!Any(usage & ETextureUsageFlags::Sampled))
                flags |= D3D12_RESOURCE_FLAG_DENY_SHADER_RESOURCE;
        }
        //! TransferSrc/TransferDst/Sampled are always allowed, no flag

        return flags;
    }

    D3D12_RESOURCE_DIMENSION DX12ToShiftTextureType(ETextureType type) {
        switch (type) {
            case ETextureType::Texture1D: return D3D12_RESOURCE_DIMENSION_TEXTURE1D;
            case ETextureType::Texture2D: return D3D12_RESOURCE_DIMENSION_TEXTURE2D;
            case ETextureType::Texture3D: return D3D12_RESOURCE_DIMENSION_TEXTURE3D;
            default:                      return D3D12_RESOURCE_DIMENSION_UNKNOWN;
        }
    }

    namespace {
        //! Everything but TopOfPipe/BottomOfPipe, which the callers handle
        D3D12_BARRIER_SYNC ShiftToDX12SyncCommon(EPipelineStageFlags stages) {
            D3D12_BARRIER_SYNC sync = D3D12_BARRIER_SYNC_NONE;

            if (Any(stages & EPipelineStageFlags::AllCommandsBit))
                return D3D12_BARRIER_SYNC_ALL;
            //! Blit has no D3D12 counterpart (BlitTexture is Vulkan-only), so wait on everything rather than nothing
            if (Any(stages & EPipelineStageFlags::BlitBit))
                return D3D12_BARRIER_SYNC_ALL;

            if (Any(stages & EPipelineStageFlags::AllGraphicsBit))
                sync |= D3D12_BARRIER_SYNC_DRAW | D3D12_BARRIER_SYNC_EXECUTE_INDIRECT;
            if (Any(stages & EPipelineStageFlags::DrawIndirectBit))
                sync |= D3D12_BARRIER_SYNC_EXECUTE_INDIRECT;
            if (Any(stages & EPipelineStageFlags::VertexInputBit))
                sync |= D3D12_BARRIER_SYNC_INDEX_INPUT | D3D12_BARRIER_SYNC_VERTEX_SHADING;
            if (Any(stages & EPipelineStageFlags::IndexInputBit))
                sync |= D3D12_BARRIER_SYNC_INDEX_INPUT;
            //! Vertex buffer reads sync on VERTEX_SHADING in D3D12
            if (Any(stages & (EPipelineStageFlags::VertexAttributeInputBit |
                              EPipelineStageFlags::VertexShaderBit |
                              EPipelineStageFlags::TessellationControlShaderBit |
                              EPipelineStageFlags::TessellationEvaluationShaderBit |
                              EPipelineStageFlags::GeometryShaderBit |
                              EPipelineStageFlags::PreRasterizationShadersBit)))
                sync |= D3D12_BARRIER_SYNC_VERTEX_SHADING;
            if (Any(stages & EPipelineStageFlags::FragmentShaderBit))
                sync |= D3D12_BARRIER_SYNC_PIXEL_SHADING;
            if (Any(stages & (EPipelineStageFlags::EarlyFragmentTestsBit | EPipelineStageFlags::LateFragmentTestsBit)))
                sync |= D3D12_BARRIER_SYNC_DEPTH_STENCIL;
            if (Any(stages & EPipelineStageFlags::ColorAttachmentOutputBit))
                sync |= D3D12_BARRIER_SYNC_RENDER_TARGET;
            if (Any(stages & EPipelineStageFlags::ComputeShaderBit))
                sync |= D3D12_BARRIER_SYNC_COMPUTE_SHADING;
            if (Any(stages & EPipelineStageFlags::AllTransferBit))
                sync |= D3D12_BARRIER_SYNC_COPY | D3D12_BARRIER_SYNC_RESOLVE | D3D12_BARRIER_SYNC_CLEAR_UNORDERED_ACCESS_VIEW;
            if (Any(stages & EPipelineStageFlags::CopyBit))
                sync |= D3D12_BARRIER_SYNC_COPY;
            if (Any(stages & EPipelineStageFlags::ResolveBit))
                sync |= D3D12_BARRIER_SYNC_RESOLVE;
            //! RTV/DSV clears sync on RENDER_TARGET/DEPTH_STENCIL, only the UAV clear has its own bit
            if (Any(stages & EPipelineStageFlags::ClearBit))
                sync |= D3D12_BARRIER_SYNC_CLEAR_UNORDERED_ACCESS_VIEW;
            //! HostBit: no GPU scope in D3D12, the fence is the host sync

            return sync;
        }
    }

    D3D12_BARRIER_SYNC ShiftToDX12SyncBefore(EPipelineStageFlags stages) {
        //! As a source, TopOfPipe waits on nothing and BottomOfPipe on everything
        if (Any(stages & EPipelineStageFlags::BottomOfPipeBit))
            return D3D12_BARRIER_SYNC_ALL;
        return ShiftToDX12SyncCommon(stages);
    }

    D3D12_BARRIER_SYNC ShiftToDX12SyncAfter(EPipelineStageFlags stages) {
        //! As a destination, TopOfPipe blocks everything and BottomOfPipe nothing
        if (Any(stages & EPipelineStageFlags::TopOfPipeBit))
            return D3D12_BARRIER_SYNC_ALL;
        return ShiftToDX12SyncCommon(stages);
    }

    D3D12_BARRIER_ACCESS ShiftToDX12BarrierAccess(EAccessFlags access) {
        if (Any(access & (EAccessFlags::MemoryReadBit | EAccessFlags::MemoryWriteBit)))
            return D3D12_BARRIER_ACCESS_COMMON;

        D3D12_BARRIER_ACCESS result = D3D12_BARRIER_ACCESS_COMMON;

        if (Any(access & EAccessFlags::IndirectCommandReadBit))
            result |= D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT;
        if (Any(access & EAccessFlags::IndexReadBit))
            result |= D3D12_BARRIER_ACCESS_INDEX_BUFFER;
        if (Any(access & EAccessFlags::VertexAttributeReadBit))
            result |= D3D12_BARRIER_ACCESS_VERTEX_BUFFER;
        if (Any(access & EAccessFlags::UniformReadBit))
            result |= D3D12_BARRIER_ACCESS_CONSTANT_BUFFER;
        //! ShaderReadBit is what textures use (LayoutTo*Access), so it maps to SRV; storage goes through the explicit storage bits
        if (Any(access & (EAccessFlags::ShaderReadBit | EAccessFlags::ShaderSampledReadBit | EAccessFlags::InputAttachmentReadBit)))
            result |= D3D12_BARRIER_ACCESS_SHADER_RESOURCE;
        if (Any(access & (EAccessFlags::ShaderWriteBit | EAccessFlags::ShaderStorageReadBit | EAccessFlags::ShaderStorageWriteBit)))
            result |= D3D12_BARRIER_ACCESS_UNORDERED_ACCESS;
        if (Any(access & (EAccessFlags::ColorAttachmentReadBit | EAccessFlags::ColorAttachmentWriteBit)))
            result |= D3D12_BARRIER_ACCESS_RENDER_TARGET;
        if (Any(access & EAccessFlags::DepthStencilAttachmentReadBit))
            result |= D3D12_BARRIER_ACCESS_DEPTH_STENCIL_READ;
        if (Any(access & EAccessFlags::DepthStencilAttachmentWriteBit))
            result |= D3D12_BARRIER_ACCESS_DEPTH_STENCIL_WRITE;
        if (Any(access & EAccessFlags::TransferReadBit))
            result |= D3D12_BARRIER_ACCESS_COPY_SOURCE;
        if (Any(access & EAccessFlags::TransferWriteBit))
            result |= D3D12_BARRIER_ACCESS_COPY_DEST;
        //! HostRead/HostWrite: no D3D12 access

        return result == D3D12_BARRIER_ACCESS_COMMON ? D3D12_BARRIER_ACCESS_NO_ACCESS : result;
    }

    D3D12_BARRIER_SUBRESOURCE_RANGE ShiftToDX12SubresourceRange(const TextureSubresourceRange& range) {
        //! Depth is plane 0, stencil plane 1, color formats have one plane
        //! TODO: [CONSPECT]: Planes are pretty much parts of the immage we include or now in out range, kind of like texture arrays? But in videos different planes can be diff sizes
        //! Here is how they are computed: mip + slice * mips + plane * mips * slice
        // mip0  mip1  mip2
        // plane 0 (depth)
        // slice 0      0     1     2
        // slice 1      3     4     5
        // plane 1 (stencil)
        // slice 0      6     7     8
        // slice 1      9    10    11
        const bool depth = Any(range.aspect & ETextureAspect::Depth);
        const bool stencil = Any(range.aspect & ETextureAspect::Stencil);
        const uint32_t firstPlane = (stencil && !depth) ? 1 : 0;
        const uint32_t numPlanes = (depth && stencil) ? 2 : 1;

        //! TODO: [CONSPECT/BUG] NumMipLevels = 0 means only one slice of one plane from above viz would be used, numMips > - would use the formula above
        return D3D12_BARRIER_SUBRESOURCE_RANGE{
            .IndexOrFirstMipLevel = range.baseMipLevel,
            .NumMipLevels = range.levelCount,
            .FirstArraySlice = range.baseArrayLayer,
            .NumArraySlices = range.layerCount,
            .FirstPlane = firstPlane,
            .NumPlanes = numPlanes,
        };
    }

    UINT CalcSubresource(const Texture& texture, const TextureSubresourceRange& range) {
        const UINT mips = texture.GetMipCount();
        const UINT arraySize = (texture.GetType() == ETextureType::Texture3D) ? 1 : texture.GetLevels();
        const UINT plane = (range.aspect == ETextureAspect::Stencil) ? 1 : 0;
        return range.baseMipLevel + range.baseArrayLayer * mips + plane * mips * arraySize;
    }

    EPipelineStageFlags DX12ToShiftPipelineStageFlags(D3D12_BARRIER_SYNC sync) {
        if (sync == D3D12_BARRIER_SYNC_NONE)
            return EPipelineStageFlags::NoneBit;
        if (sync & D3D12_BARRIER_SYNC_ALL)
            return EPipelineStageFlags::AllCommandsBit;

        EPipelineStageFlags stages = EPipelineStageFlags::NoneBit;

        if (sync & D3D12_BARRIER_SYNC_DRAW)
            stages |= EPipelineStageFlags::AllGraphicsBit;
        if (sync & D3D12_BARRIER_SYNC_INDEX_INPUT)
            stages |= EPipelineStageFlags::IndexInputBit;
        if (sync & D3D12_BARRIER_SYNC_VERTEX_SHADING)
            stages |= EPipelineStageFlags::VertexAttributeInputBit | EPipelineStageFlags::PreRasterizationShadersBit;
        if (sync & D3D12_BARRIER_SYNC_PIXEL_SHADING)
            stages |= EPipelineStageFlags::FragmentShaderBit;
        if (sync & D3D12_BARRIER_SYNC_DEPTH_STENCIL)
            stages |= EPipelineStageFlags::EarlyFragmentTestsBit | EPipelineStageFlags::LateFragmentTestsBit;
        if (sync & D3D12_BARRIER_SYNC_RENDER_TARGET)
            stages |= EPipelineStageFlags::ColorAttachmentOutputBit;
        if (sync & D3D12_BARRIER_SYNC_COMPUTE_SHADING)
            stages |= EPipelineStageFlags::ComputeShaderBit;
        if (sync & D3D12_BARRIER_SYNC_ALL_SHADING)
            stages |= EPipelineStageFlags::PreRasterizationShadersBit | EPipelineStageFlags::FragmentShaderBit | EPipelineStageFlags::ComputeShaderBit;
        if (sync & D3D12_BARRIER_SYNC_NON_PIXEL_SHADING)
            stages |= EPipelineStageFlags::PreRasterizationShadersBit | EPipelineStageFlags::ComputeShaderBit;
        if (sync & D3D12_BARRIER_SYNC_COPY)
            stages |= EPipelineStageFlags::CopyBit;
        if (sync & D3D12_BARRIER_SYNC_RESOLVE)
            stages |= EPipelineStageFlags::ResolveBit;
        if (sync & D3D12_BARRIER_SYNC_EXECUTE_INDIRECT)
            stages |= EPipelineStageFlags::DrawIndirectBit;
        if (sync & D3D12_BARRIER_SYNC_CLEAR_UNORDERED_ACCESS_VIEW)
            stages |= EPipelineStageFlags::ClearBit;

        //! Raytracing/video/split have no Shift stage yet
        constexpr D3D12_BARRIER_SYNC NO_SHIFT_EQUIVALENT =
            D3D12_BARRIER_SYNC_RAYTRACING |
            D3D12_BARRIER_SYNC_EMIT_RAYTRACING_ACCELERATION_STRUCTURE_POSTBUILD_INFO |
            D3D12_BARRIER_SYNC_BUILD_RAYTRACING_ACCELERATION_STRUCTURE |
            D3D12_BARRIER_SYNC_COPY_RAYTRACING_ACCELERATION_STRUCTURE |
            D3D12_BARRIER_SYNC_VIDEO_DECODE |
            D3D12_BARRIER_SYNC_VIDEO_PROCESS |
            D3D12_BARRIER_SYNC_VIDEO_ENCODE;
        if (sync & NO_SHIFT_EQUIVALENT)
            stages |= EPipelineStageFlags::AllCommandsBit;

        return stages;
    }

    EAccessFlags DX12ToShiftAccessFlags(D3D12_BARRIER_ACCESS access) {
        if (access == D3D12_BARRIER_ACCESS_NO_ACCESS)
            return EAccessFlags::NoneBit;
        if (access == D3D12_BARRIER_ACCESS_COMMON)
            return EAccessFlags::MemoryReadBit | EAccessFlags::MemoryWriteBit;

        EAccessFlags result = EAccessFlags::NoneBit;

        if (access & D3D12_BARRIER_ACCESS_VERTEX_BUFFER)
            result |= EAccessFlags::VertexAttributeReadBit;
        if (access & D3D12_BARRIER_ACCESS_CONSTANT_BUFFER)
            result |= EAccessFlags::UniformReadBit;
        if (access & D3D12_BARRIER_ACCESS_INDEX_BUFFER)
            result |= EAccessFlags::IndexReadBit;
        if (access & D3D12_BARRIER_ACCESS_RENDER_TARGET)
            result |= EAccessFlags::ColorAttachmentReadBit | EAccessFlags::ColorAttachmentWriteBit;
        if (access & D3D12_BARRIER_ACCESS_UNORDERED_ACCESS)
            result |= EAccessFlags::ShaderStorageReadBit | EAccessFlags::ShaderStorageWriteBit;
        if (access & D3D12_BARRIER_ACCESS_DEPTH_STENCIL_WRITE)
            result |= EAccessFlags::DepthStencilAttachmentWriteBit;
        if (access & D3D12_BARRIER_ACCESS_DEPTH_STENCIL_READ)
            result |= EAccessFlags::DepthStencilAttachmentReadBit;
        if (access & D3D12_BARRIER_ACCESS_SHADER_RESOURCE)
            result |= EAccessFlags::ShaderReadBit;
        if (access & D3D12_BARRIER_ACCESS_INDIRECT_ARGUMENT)
            result |= EAccessFlags::IndirectCommandReadBit;
        if (access & (D3D12_BARRIER_ACCESS_COPY_SOURCE | D3D12_BARRIER_ACCESS_RESOLVE_SOURCE))
            result |= EAccessFlags::TransferReadBit;
        if (access & (D3D12_BARRIER_ACCESS_COPY_DEST | D3D12_BARRIER_ACCESS_RESOLVE_DEST))
            result |= EAccessFlags::TransferWriteBit;

        //! Stream output/raytracing/shading rate/video have no Shift access, be conservative
        constexpr D3D12_BARRIER_ACCESS NO_SHIFT_EQUIVALENT =
            D3D12_BARRIER_ACCESS_STREAM_OUTPUT |
            D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_READ |
            D3D12_BARRIER_ACCESS_RAYTRACING_ACCELERATION_STRUCTURE_WRITE |
            D3D12_BARRIER_ACCESS_SHADING_RATE_SOURCE |
            D3D12_BARRIER_ACCESS_VIDEO_DECODE_READ |
            D3D12_BARRIER_ACCESS_VIDEO_DECODE_WRITE |
            D3D12_BARRIER_ACCESS_VIDEO_PROCESS_READ |
            D3D12_BARRIER_ACCESS_VIDEO_PROCESS_WRITE |
            D3D12_BARRIER_ACCESS_VIDEO_ENCODE_READ |
            D3D12_BARRIER_ACCESS_VIDEO_ENCODE_WRITE;
        if (access & NO_SHIFT_EQUIVALENT)
            result |= EAccessFlags::MemoryReadBit | EAccessFlags::MemoryWriteBit;

        return result;
    }

    EResourceLayout DX12ToShiftResourceLayout(D3D12_BARRIER_LAYOUT layout) {
        switch (layout) {
            case D3D12_BARRIER_LAYOUT_UNDEFINED:
                return EResourceLayout::Undefined;
            case D3D12_BARRIER_LAYOUT_RENDER_TARGET:
                return EResourceLayout::ColorAttachmentOptimal;
            case D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_WRITE:
                return EResourceLayout::DepthStencilAttachmentOptimal;
            case D3D12_BARRIER_LAYOUT_DEPTH_STENCIL_READ:
                return EResourceLayout::DepthStencilReadOnlyOptimal;
            case D3D12_BARRIER_LAYOUT_SHADER_RESOURCE:
            case D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_SHADER_RESOURCE:
            case D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_SHADER_RESOURCE:
                return EResourceLayout::ShaderReadOnlyOptimal;
            case D3D12_BARRIER_LAYOUT_COPY_SOURCE:
            case D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_SOURCE:
            case D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_SOURCE:
                return EResourceLayout::TransferSrcOptimal;
            case D3D12_BARRIER_LAYOUT_COPY_DEST:
            case D3D12_BARRIER_LAYOUT_DIRECT_QUEUE_COPY_DEST:
            case D3D12_BARRIER_LAYOUT_COMPUTE_QUEUE_COPY_DEST:
                return EResourceLayout::TransferDstOptimal;
            //! COMMON (== PRESENT), GENERIC_READ, UNORDERED_ACCESS and the rest: Vulkan's GENERAL
            default:
                return EResourceLayout::General;
        }
    }

    D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE ShiftToDX12AttachmentLoadOperation(EAttachmentLoadOperation operation) {
        switch (operation) {
            case EAttachmentLoadOperation::Load:     return D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
            case EAttachmentLoadOperation::Clear:    return D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR;
            case EAttachmentLoadOperation::DontCare: return D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_DISCARD;
            default:                                 return D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE;
        }
    }

    D3D12_RENDER_PASS_ENDING_ACCESS_TYPE ShiftToDX12AttachmentStoreOperation(EAttachmentStoreOperation operation) {
        switch (operation) {
            case EAttachmentStoreOperation::Store:    return D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
            case EAttachmentStoreOperation::DontCare: return D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD;
            default:                                  return D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE;
        }
    }

    D3D12_RENDER_TARGET_VIEW_DESC MakeRTVDesc(const TextureDescriptor& desc, uint32_t mip, uint32_t firstLayer, uint32_t layerCount) {
        D3D12_RENDER_TARGET_VIEW_DESC rtv{};
        rtv.Format = ShiftToDX12TextureFormat(desc.format);
        const bool isArray = desc.levels > 1;

        switch (desc.textureType) {
            case ETextureType::Texture1D:
                if (isArray) {
                    rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1DARRAY;
                    rtv.Texture1DArray = {.MipSlice = mip, .FirstArraySlice = firstLayer, .ArraySize = layerCount};
                } else {
                    rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE1D;
                    rtv.Texture1D = {.MipSlice = mip};
                }
                break;
            case ETextureType::Texture2D:
                if (isArray) {
                    rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2DARRAY;
                    rtv.Texture2DArray = {.MipSlice = mip, .FirstArraySlice = firstLayer, .ArraySize = layerCount, .PlaneSlice = 0};
                } else {
                    rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
                    rtv.Texture2D = {.MipSlice = mip, .PlaneSlice = 0};
                }
                break;
            case ETextureType::Texture3D:
                rtv.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE3D;
                rtv.Texture3D = {.MipSlice = mip, .FirstWSlice = firstLayer, .WSize = layerCount};
                break;
        }
        return rtv;
    }

    D3D12_DEPTH_STENCIL_VIEW_DESC MakeDSVDesc(const TextureDescriptor& desc, uint32_t mip, uint32_t firstLayer, uint32_t layerCount) {
        D3D12_DEPTH_STENCIL_VIEW_DESC dsv{};
        dsv.Format = ShiftToDX12TextureFormat(desc.format);

        if (desc.levels > 1) {
            dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2DARRAY;
            dsv.Texture2DArray = {.MipSlice = mip, .FirstArraySlice = firstLayer, .ArraySize = layerCount};
        } else {
            dsv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
            dsv.Texture2D = {.MipSlice = mip};
        }
        return dsv;
    }

    DXGI_FORMAT ShiftToDX12VertexFormat(EVertexAttributeFormat format) {
        switch (format) {
            case EVertexAttributeFormat::R32G32_SignedFloat:       return DXGI_FORMAT_R32G32_FLOAT;
            case EVertexAttributeFormat::R32G32B32_SignedFloat:    return DXGI_FORMAT_R32G32B32_FLOAT;
            case EVertexAttributeFormat::R32G32B32A32_SignedFloat: return DXGI_FORMAT_R32G32B32A32_FLOAT;
            default:                                               return DXGI_FORMAT_UNKNOWN;
        }
    }

    D3D12_INPUT_CLASSIFICATION ShiftToDX12VertexInputRate(EVertexInputRate rate) {
        return rate == EVertexInputRate::PerInstance ? D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA : D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    }

    D3D12_PRIMITIVE_TOPOLOGY_TYPE ShiftToDX12PrimitiveTopologyType(EPrimitiveTopology topology) {
        switch (topology) {
            case EPrimitiveTopology::PointList:
                return D3D12_PRIMITIVE_TOPOLOGY_TYPE_POINT;
            case EPrimitiveTopology::LineList:
            case EPrimitiveTopology::LineStrip:
            case EPrimitiveTopology::LineListAdjacency:
            case EPrimitiveTopology::LineStripAdjacency:
                return D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE;
            case EPrimitiveTopology::PatchList:
                return D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH;
            default:
                return D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        }
    }

    D3D12_PRIMITIVE_TOPOLOGY ShiftToDX12PrimitiveTopology(EPrimitiveTopology topology) {
        switch (topology) {
            case EPrimitiveTopology::PointList:              return D3D_PRIMITIVE_TOPOLOGY_POINTLIST;
            case EPrimitiveTopology::LineList:               return D3D_PRIMITIVE_TOPOLOGY_LINELIST;
            case EPrimitiveTopology::LineStrip:              return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP;
            case EPrimitiveTopology::TriangleList:           return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
            case EPrimitiveTopology::TriangleStrip:          return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
            //! Optional in D3D12, needs D3D12_FEATURE_DATA_D3D12_OPTIONS15::TriangleFanSupported
            case EPrimitiveTopology::TriangleFan:            return D3D_PRIMITIVE_TOPOLOGY_TRIANGLEFAN;
            case EPrimitiveTopology::LineListAdjacency:      return D3D_PRIMITIVE_TOPOLOGY_LINELIST_ADJ;
            case EPrimitiveTopology::LineStripAdjacency:     return D3D_PRIMITIVE_TOPOLOGY_LINESTRIP_ADJ;
            case EPrimitiveTopology::TriangleListAdjacency:  return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST_ADJ;
            case EPrimitiveTopology::TriangleStripAdjacency: return D3D_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP_ADJ;
            //! The control point count is part of the topology so I take 3
            case EPrimitiveTopology::PatchList:              return D3D_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST;
            default:                                         return D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
        }
    }

    D3D12_FILL_MODE ShiftToDX12PolygonMode(EPolygonMode mode) {
        //! No point fill in D3D12, falls back to solid
        return mode == EPolygonMode::Line ? D3D12_FILL_MODE_WIREFRAME : D3D12_FILL_MODE_SOLID;
    }

    D3D12_CULL_MODE ShiftToDX12CullMode(ECullMode mode) {
        switch (mode) {
            case ECullMode::Front: return D3D12_CULL_MODE_FRONT;
            case ECullMode::Back:  return D3D12_CULL_MODE_BACK;
            default:               return D3D12_CULL_MODE_NONE;
        }
    }

    BOOL ShiftToDX12WindingOrder(EWindingOrder order) {
        return order == EWindingOrder::CounterClockwise;
    }

    UINT8 ShiftToDX12ColorWriteMask(EColorWriteMask mask) {
        //! Same bits as D3D12_COLOR_WRITE_ENABLE
        return static_cast<UINT8>(mask);
    }

    D3D12_BLEND ShiftToDX12BlendFactor(EBlendFactor factor) {
        switch (factor) {
            case EBlendFactor::Zero:                  return D3D12_BLEND_ZERO;
            case EBlendFactor::One:                   return D3D12_BLEND_ONE;
            case EBlendFactor::SourceColor:           return D3D12_BLEND_SRC_COLOR;
            case EBlendFactor::OneMinusSourceColor:   return D3D12_BLEND_INV_SRC_COLOR;
            case EBlendFactor::DestColor:             return D3D12_BLEND_DEST_COLOR;
            case EBlendFactor::OneMinusDestColor:     return D3D12_BLEND_INV_DEST_COLOR;
            case EBlendFactor::SourceAlpha:           return D3D12_BLEND_SRC_ALPHA;
            case EBlendFactor::OneMinusSourceAlpha:   return D3D12_BLEND_INV_SRC_ALPHA;
            case EBlendFactor::DestAlpha:             return D3D12_BLEND_DEST_ALPHA;
            case EBlendFactor::OneMinusDestAlpha:     return D3D12_BLEND_INV_DEST_ALPHA;
            case EBlendFactor::ConstantColor:         return D3D12_BLEND_BLEND_FACTOR;
            case EBlendFactor::OneMinusConstantColor: return D3D12_BLEND_INV_BLEND_FACTOR;
            //! Optional in D3D12, needs D3D12_FEATURE_DATA_D3D12_OPTIONS13::AlphaBlendFactorSupported
            case EBlendFactor::ConstantAlpha:         return D3D12_BLEND_ALPHA_FACTOR;
            case EBlendFactor::OneMinusConstantAlpha: return D3D12_BLEND_INV_ALPHA_FACTOR;
            case EBlendFactor::SourceAlphaSaturate:   return D3D12_BLEND_SRC_ALPHA_SAT;
            case EBlendFactor::Source1Color:          return D3D12_BLEND_SRC1_COLOR;
            case EBlendFactor::OneMinusSource1Color:  return D3D12_BLEND_INV_SRC1_COLOR;
            case EBlendFactor::Source1Alpha:          return D3D12_BLEND_SRC1_ALPHA;
            case EBlendFactor::OneMinusSource1Alpha:  return D3D12_BLEND_INV_SRC1_ALPHA;
            default:                                  return D3D12_BLEND_ONE;
        }
    }

    D3D12_BLEND ShiftToDX12AlphaBlendFactor(EBlendFactor factor) {
        switch (factor) {
            case EBlendFactor::SourceColor:           return D3D12_BLEND_SRC_ALPHA;
            case EBlendFactor::OneMinusSourceColor:   return D3D12_BLEND_INV_SRC_ALPHA;
            case EBlendFactor::DestColor:             return D3D12_BLEND_DEST_ALPHA;
            case EBlendFactor::OneMinusDestColor:     return D3D12_BLEND_INV_DEST_ALPHA;
            case EBlendFactor::Source1Color:          return D3D12_BLEND_SRC1_ALPHA;
            case EBlendFactor::OneMinusSource1Color:  return D3D12_BLEND_INV_SRC1_ALPHA;
            //! BLEND_FACTOR already means the constant's alpha in the alpha equation
            case EBlendFactor::ConstantAlpha:         return D3D12_BLEND_BLEND_FACTOR;
            case EBlendFactor::OneMinusConstantAlpha: return D3D12_BLEND_INV_BLEND_FACTOR;
            default:                                  return ShiftToDX12BlendFactor(factor);
        }
    }

    D3D12_BLEND_OP ShiftToDX12BlendOperation(EBlendOperation operation) {
        switch (operation) {
            case EBlendOperation::Add:             return D3D12_BLEND_OP_ADD;
            case EBlendOperation::Subtract:        return D3D12_BLEND_OP_SUBTRACT;
            case EBlendOperation::ReverseSubtract: return D3D12_BLEND_OP_REV_SUBTRACT;
            case EBlendOperation::Min:             return D3D12_BLEND_OP_MIN;
            case EBlendOperation::Max:             return D3D12_BLEND_OP_MAX;
            default:                               return D3D12_BLEND_OP_ADD;
        }
    }

    D3D12_LOGIC_OP ShiftToDX12LogicalOperation(PipelineDescriptor::ColorBlendConfig::ELogicalOperation operation) {
        using ELogicalOperation = PipelineDescriptor::ColorBlendConfig::ELogicalOperation;
        switch (operation) {
            case ELogicalOperation::Clear:        return D3D12_LOGIC_OP_CLEAR;
            case ELogicalOperation::AND:          return D3D12_LOGIC_OP_AND;
            case ELogicalOperation::ANDReverse:   return D3D12_LOGIC_OP_AND_REVERSE;
            case ELogicalOperation::Copy:         return D3D12_LOGIC_OP_COPY;
            case ELogicalOperation::ANDInverted:  return D3D12_LOGIC_OP_AND_INVERTED;
            case ELogicalOperation::Noop:         return D3D12_LOGIC_OP_NOOP;
            case ELogicalOperation::XOR:          return D3D12_LOGIC_OP_XOR;
            case ELogicalOperation::OR:           return D3D12_LOGIC_OP_OR;
            case ELogicalOperation::NOR:          return D3D12_LOGIC_OP_NOR;
            case ELogicalOperation::Equivalent:   return D3D12_LOGIC_OP_EQUIV;
            case ELogicalOperation::Invert:       return D3D12_LOGIC_OP_INVERT;
            case ELogicalOperation::ORReverse:    return D3D12_LOGIC_OP_OR_REVERSE;
            case ELogicalOperation::CopyInverted: return D3D12_LOGIC_OP_COPY_INVERTED;
            case ELogicalOperation::ORInverted:   return D3D12_LOGIC_OP_OR_INVERTED;
            case ELogicalOperation::NAND:         return D3D12_LOGIC_OP_NAND;
            case ELogicalOperation::Set:          return D3D12_LOGIC_OP_SET;
            default:                              return D3D12_LOGIC_OP_NOOP;
        }
    }

    D3D12_COMPARISON_FUNC ShiftToDX12CompareOperation(ECompareOperation compareOp) {
        switch (compareOp) {
            case ECompareOperation::Never:          return D3D12_COMPARISON_FUNC_NEVER;
            case ECompareOperation::Less:           return D3D12_COMPARISON_FUNC_LESS;
            case ECompareOperation::Equal:          return D3D12_COMPARISON_FUNC_EQUAL;
            case ECompareOperation::LessOrEqual:    return D3D12_COMPARISON_FUNC_LESS_EQUAL;
            case ECompareOperation::Greater:        return D3D12_COMPARISON_FUNC_GREATER;
            case ECompareOperation::NotEqual:       return D3D12_COMPARISON_FUNC_NOT_EQUAL;
            case ECompareOperation::GreaterOrEqual: return D3D12_COMPARISON_FUNC_GREATER_EQUAL;
            case ECompareOperation::Always:         return D3D12_COMPARISON_FUNC_ALWAYS;
            default:                                return D3D12_COMPARISON_FUNC_ALWAYS;
        }
    }

    D3D12_STENCIL_OP ShiftToDX12StencilOp(EStencilOp op) {
        switch (op) {
            case EStencilOp::Keep:           return D3D12_STENCIL_OP_KEEP;
            case EStencilOp::Zero:           return D3D12_STENCIL_OP_ZERO;
            case EStencilOp::Replace:        return D3D12_STENCIL_OP_REPLACE;
            case EStencilOp::IncrementClamp: return D3D12_STENCIL_OP_INCR_SAT;
            case EStencilOp::DecrementClamp: return D3D12_STENCIL_OP_DECR_SAT;
            case EStencilOp::Invert:         return D3D12_STENCIL_OP_INVERT;
            case EStencilOp::IncrementWrap:  return D3D12_STENCIL_OP_INCR;
            case EStencilOp::DecrementWrap:  return D3D12_STENCIL_OP_DECR;
            default:                         return D3D12_STENCIL_OP_KEEP;
        }
    }

    D3D12_SHADER_VISIBILITY ShiftToDX12BindingVisibility(EBindingVisibility visibility) {
        switch (visibility) {
            case EBindingVisibility::Vertex:                return D3D12_SHADER_VISIBILITY_VERTEX;
            case EBindingVisibility::TesselationControl:    return D3D12_SHADER_VISIBILITY_HULL;
            case EBindingVisibility::TesselationEvaluation: return D3D12_SHADER_VISIBILITY_DOMAIN;
            case EBindingVisibility::Geometry:              return D3D12_SHADER_VISIBILITY_GEOMETRY;
            case EBindingVisibility::Fragment:              return D3D12_SHADER_VISIBILITY_PIXEL;
            //! Compute has no value of its own
            default:                                        return D3D12_SHADER_VISIBILITY_ALL;
        }
    }

    D3D12_DESCRIPTOR_RANGE_TYPE ShiftToDX12BindingType(EBindingType bindingType, bool writable) {
        switch (bindingType) {
            case EBindingType::Sampler:
                return D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
            case EBindingType::UniformBuffer:
            case EBindingType::UniformBufferDynamic:
                return D3D12_DESCRIPTOR_RANGE_TYPE_CBV;
            case EBindingType::StorageImage:
            case EBindingType::StorageTexelBuffer:
                return D3D12_DESCRIPTOR_RANGE_TYPE_UAV;
            case EBindingType::StorageBuffer:
            case EBindingType::StorageBufferDynamic:
                return writable ? D3D12_DESCRIPTOR_RANGE_TYPE_UAV : D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
            //! CombinedImageSampler doesn't exist in D3D12,so this is only its image half
            default:
                return D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        }
    }

    D3D12_RASTERIZER_DESC ShiftToDX12RasterizerState(const PipelineDescriptor::RasterizerStateDesc& desc) {
        D3D12_RASTERIZER_DESC raster{};
        raster.FillMode = ShiftToDX12PolygonMode(desc.polygoneMode);
        raster.CullMode = ShiftToDX12CullMode(desc.cullMode);
        raster.FrontCounterClockwise = ShiftToDX12WindingOrder(desc.windingOrder);
        //! Clip is the opposite of Vulkan's clamp
        raster.DepthClipEnable = !desc.depthClampEnable;
        if (desc.depthBias.enable) {
            raster.DepthBias = static_cast<INT>(desc.depthBias.constantFactor);
            raster.DepthBiasClamp = desc.depthBias.clamp;
            raster.SlopeScaledDepthBias = desc.depthBias.slopeFactor;
        }
        return raster;
    }

    D3D12_BLEND_DESC ShiftToDX12ColorBlendConfig(const PipelineDescriptor::ColorBlendConfig& config) {
        D3D12_BLEND_DESC blend{};
        //! Allow blending on all RTs, default is false, can be enabled only of no logical op
        blend.IndependentBlendEnable = config.attachments.size() > 1 && !config.logicalOpEnabled;

        const size_t count = std::min<size_t>(config.attachments.size(), D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT);
        for (size_t i = 0; i < count; ++i) {
            const auto& att = config.attachments[i];
            blend.RenderTarget[i] = D3D12_RENDER_TARGET_BLEND_DESC{
                .BlendEnable = att.blendEnabled,
                .LogicOpEnable = config.logicalOpEnabled,
                .SrcBlend = ShiftToDX12BlendFactor(att.sourceColorBlendFactor),
                .DestBlend = ShiftToDX12BlendFactor(att.destinationColorBlendFactor),
                .BlendOp = ShiftToDX12BlendOperation(att.colorBlendOperation),
                .SrcBlendAlpha = ShiftToDX12AlphaBlendFactor(att.sourceAlphaBlendFactor),
                .DestBlendAlpha = ShiftToDX12AlphaBlendFactor(att.destinationAlphaBlendFactor),
                .BlendOpAlpha = ShiftToDX12BlendOperation(att.alphaBlendOperation),
                .LogicOp = ShiftToDX12LogicalOperation(config.logicalOperation),
                .RenderTargetWriteMask = ShiftToDX12ColorWriteMask(att.colorWriteMask)
            };
        }
        return blend;
    }

    D3D12_DEPTH_STENCIL_DESC ShiftToDX12DepthStencilConfig(const PipelineDescriptor::DepthStencilConfig& config) {
        D3D12_DEPTH_STENCIL_DESC depthStencil{};
        depthStencil.DepthEnable = config.depthTestEnabled;
        depthStencil.DepthWriteMask = config.depthWriteEnabled ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
        depthStencil.DepthFunc = ShiftToDX12CompareOperation(config.depthFunction);
        //! TODO [FEATURE] add support for stencil
        depthStencil.StencilEnable = config.stencilTestEnabled;
        return depthStencil;
    }
}
