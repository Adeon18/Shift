#include "DX12CommandBuffer.hpp"

#include <cassert>
#include <array>

#include "DX12Buffer.hpp"
#include "DX12Pipeline.hpp"
#include "DX12Semaphore.hpp"
#include "DX12Texture.hpp"
#include "../Common/NotImplemented.hpp"

#include "Utility/DX12UtilCore.hpp"
#include "Utility/DX12UtilRHI.hpp"

namespace Shift::DX12 {
    D3D12_COMMAND_LIST_TYPE DX12ToShiftCommandListType(EPoolQueueType type) {
        switch (type) {
            case EPoolQueueType::Compute:
                return D3D12_COMMAND_LIST_TYPE_COMPUTE;
            case EPoolQueueType::Graphics:
                return D3D12_COMMAND_LIST_TYPE_DIRECT;
            default:
                return D3D12_COMMAND_LIST_TYPE_COPY;
        }
    }
    CommandPool::CommandPool(const Device* device, EPoolQueueType type): m_device{device}, m_type{type} {
        //! TODO: fail check?
        m_allocator = m_device->CreateCommandAllocator(DX12ToShiftCommandListType(m_type));
    }

    void CommandPool::Reset() const { m_allocator->Reset(); }
    EPoolQueueType CommandPool::GetType() const { return m_type; }

    CommandPool::~CommandPool() = default;

    CommandBuffer::CommandBuffer(const Device *device, const CommandPool &pool): m_device{device}, m_pool{pool.m_allocator.Get()},  m_poolType{pool.GetType()} {
        //! Flags do not exist yet lol so this could have been rolled into device
        m_commandList = m_device->CreateCommandList(DX12ToShiftCommandListType(m_poolType), D3D12_COMMAND_LIST_FLAG_NONE);
    }

    bool CommandBuffer::IsValid() const { return m_commandList != nullptr; }

    bool CommandBuffer::Begin() {
        if (FAILED(m_commandList->Reset(m_pool, nullptr))) {
            SRHI_LOG(Error, "Failed to begin command buffer \"{}\"", m_name);
            return false;
        }

        if (m_poolType != EPoolQueueType::Transfer) {
            ID3D12DescriptorHeap* heaps[2] = {m_device->GetSRVHeap(), m_device->GetSamplerHeap()};
            m_commandList->SetDescriptorHeaps(2, heaps);
        }

        return true;
    }
    //! TODO: What the fuck do I do with this Vulkan shit now
    bool CommandBuffer::BeginSecondary(const SecondaryBufferBeginPayload& payload) { SRHI_NOT_IMPLEMENTED(); }

    bool CommandBuffer::End() const {
        if (FAILED(m_commandList->Close())) {
            SRHI_LOG(Error, "Failed to close command buffer \"{}\"", m_name);
            return false;
        }
        return true;
    }

    void CommandBuffer::Reset() {
        Begin();
        //! TODO: Cpu stat clears
    }

    void CommandBuffer::SetDebugName(const char* name) const {
        if (FAILED(m_commandList->SetName(Util::DXStrToWide(name).c_str()))) {
            SRHI_LOG(Error, "Failed to set the command buffer name!");
            return;
        }
        m_name = name;
    }

    void CommandBuffer::PushDebugGroup(const char* label, const DebugLabelColor& color, bool timed) { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::PopDebugGroup() { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::InsertDebugLabel(const char* label, const DebugLabelColor& color) const { SRHI_NOT_IMPLEMENTED(); }

    void CommandBuffer::PushTimeRange(const char* name) { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::PopTimeRange() { SRHI_NOT_IMPLEMENTED(); }
    std::vector<GPUTimeRange> CommandBuffer::CollectTimeRanges() { SRHI_NOT_IMPLEMENTED(); }

    void CommandBuffer::BeginRenderPass(const RenderPassDescriptor& desc,
        std::span<Texture*> colorTextures, std::span<const EResourceLayout> colorLayouts,
        std::optional<Texture*> depthTexture, EResourceLayout depthLayout) const
    {
        std::vector<D3D12_RENDER_PASS_RENDER_TARGET_DESC> rtDescs;
        std::optional<D3D12_RENDER_PASS_DEPTH_STENCIL_DESC> dsDesc;

        rtDescs.reserve(colorTextures.size());

        for (uint32_t i = 0; i < desc.colorAttachments.size(); i++) {
            const Texture* colTex = colorTextures[i];
            const RenderPassDescriptor::RenderPassAttachmentInfo& att = desc.colorAttachments[i];
            const D3D12_CLEAR_VALUE clearColor{ Util::ShiftToDX12TextureFormat(colTex->GetFormat()), {
                att.clearValue.color.float32[0],
                att.clearValue.color.float32[1],
                att.clearValue.color.float32[2],
                att.clearValue.color.float32[3]
            } };

            D3D12_RENDER_PASS_BEGINNING_ACCESS rtvBegin{
                Util::ShiftToDX12AttachmentLoadOperation(att.loadOperation),
                { clearColor }
            };

            D3D12_RENDER_PASS_ENDING_ACCESS rtvEnd{
                Util::ShiftToDX12AttachmentStoreOperation(att.storeOperation),
                {}
            };

            rtDescs.emplace_back(colTex->DX_GetRtvOrDsvCpuHandle(), rtvBegin, rtvEnd);
        }

        if (depthTexture.has_value() && desc.depthAttachment.has_value()) {
            const Texture* depthTex = *depthTexture;
            const RenderPassDescriptor::RenderPassAttachmentInfo& att = *desc.depthAttachment;

            D3D12_CLEAR_VALUE clearDepth{};
            clearDepth.Format = Util::ShiftToDX12TextureFormat(depthTex->GetFormat());
            clearDepth.DepthStencil.Depth = att.clearValue.depthStencil.depth;
            clearDepth.DepthStencil.Stencil = static_cast<UINT8>(att.clearValue.depthStencil.stencil);

            D3D12_RENDER_PASS_BEGINNING_ACCESS begin{};
            begin.Type = Util::ShiftToDX12AttachmentLoadOperation(att.loadOperation);
            begin.Clear.ClearValue = clearDepth;

            D3D12_RENDER_PASS_ENDING_ACCESS end{};
            end.Type = Util::ShiftToDX12AttachmentStoreOperation(att.storeOperation);

            const ETextureFormat format = depthTex->GetFormat();
            const bool hasStencil = format == ETextureFormat::D24_UNORM_S8_UINT || format == ETextureFormat::D32_SFLOAT_S8_UINT;
            D3D12_RENDER_PASS_BEGINNING_ACCESS stencilBegin{};
            stencilBegin.Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS;
            D3D12_RENDER_PASS_ENDING_ACCESS stencilEnd{};
            stencilEnd.Type = D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS;
            if (hasStencil) {
                stencilBegin = begin;
                stencilEnd = end;
            }

            dsDesc = D3D12_RENDER_PASS_DEPTH_STENCIL_DESC{
                .cpuDescriptor = depthTex->DX_GetRtvOrDsvCpuHandle(),
                .DepthBeginningAccess = begin,
                .StencilBeginningAccess = stencilBegin,
                .DepthEndingAccess = end,
                .StencilEndingAccess = stencilEnd,
            };
        }

        m_commandList->BeginRenderPass(colorTextures.size(), rtDescs.data(), (dsDesc.has_value()) ? &*dsDesc: nullptr, D3D12_RENDER_PASS_FLAG_NONE);
    }
    void CommandBuffer::EndRenderPass() const {
        m_commandList->EndRenderPass();
    }

    void CommandBuffer::TextureBarrier(const Texture& texture, const MemoryDependency& dependency, EResourceLayout oldLayout, EResourceLayout newLayout, const TextureSubresourceRange& range) const {
        D3D12_TEXTURE_BARRIER barrier{};
        barrier.SyncBefore = Util::ShiftToDX12SyncBefore(dependency.srcStage);
        barrier.SyncAfter = Util::ShiftToDX12SyncAfter(dependency.dstStage);
        barrier.AccessBefore = Util::ShiftToDX12BarrierAccess(dependency.srcAccess);
        barrier.AccessAfter = Util::ShiftToDX12BarrierAccess(dependency.dstAccess);
        barrier.LayoutBefore = Util::ShiftToDX12ResourceLayout(oldLayout);
        barrier.LayoutAfter = Util::ShiftToDX12ResourceLayout(newLayout);
        barrier.Subresources = Util::ShiftToDX12SubresourceRange(range);
        //barrier.Flags = 0;
        barrier.pResource = texture.DX_GetResource();

        D3D12_BARRIER_GROUP group{};
        group.Type                = D3D12_BARRIER_TYPE_TEXTURE;
        group.NumBarriers         = 1;
        group.pTextureBarriers    = &barrier;

        m_commandList->Barrier(1, &group);
    }

    EPoolQueueType CommandBuffer::GetPoolType() const { return m_poolType; }

    void CommandBuffer::ExecuteSecondaryBuffers(std::span<CommandBuffer*> secondaryBuffs) const { SRHI_NOT_IMPLEMENTED(); }

    bool CommandBuffer::Submit(std::span<TimelineSemaphore*> waitSems, std::span<uint64_t> waitVals,
                               std::span<TimelineSemaphore*> signalSems, std::span<uint64_t> sigVals) {
        ID3D12CommandQueue* submitQueue;
        switch (m_poolType) {
            case EPoolQueueType::Graphics:
                submitQueue = m_device->GetGraphicsQueue();
                break;
            case EPoolQueueType::Transfer:
                submitQueue = m_device->GetCopyQueue();
                break;
            case EPoolQueueType::Compute:
                submitQueue = m_device->GetComputeQueue();
                break;
            default:
                SRHI_LOG(Error, "Invalid queue type!");
                return false;
        }
        for (uint32_t i = 0; i < waitSems.size(); ++i) {
            waitSems[i]->Wait(waitVals[i]);
        }

        ID3D12CommandList* ppCommandLists[] = { m_commandList.Get() };
        submitQueue->ExecuteCommandLists(_countof(ppCommandLists), ppCommandLists);

        for (uint32_t i = 0; i < signalSems.size(); ++i) {
            if (FAILED(submitQueue->Signal(signalSems[i]->DX_Get(), sigVals[i]))) {
                SRHI_LOG(Critical, "Failed to signal signalSem[{}]!", i);
                return false;
            }
        }
        return true;
    }

    void CommandBuffer::CopyBufferToBuffer(const BufferOpDescriptor& srcBuf, const BufferOpDescriptor& dstBuf, uint32_t size) const {
        m_commandList->CopyBufferRegion(dstBuf.buffer->DX_GetResource(), dstBuf.offset, srcBuf.buffer->DX_GetResource(), srcBuf.offset, size);
    }
    void CommandBuffer::FillBuffer(const BufferOpDescriptor& dstBuf, uint64_t size, uint32_t value) const { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::CopyBufferToTexture(const BufferOpDescriptor& srcBuf, const TextureCopyDescriptor& dstTex) const { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::CopyTextureToBuffer(const TextureCopyDescriptor& srcTex, const BufferOpDescriptor& dstBuf) const {
        //! TODO: eh, I am lazy so asserts catch this for now
        assert(srcTex.subresourceRange.levelCount == 1 && srcTex.subresourceRange.layerCount == 1 && "One subresource per copy");
        assert(srcTex.bufferRowPitch != 0 && srcTex.bufferRowPitch % D3D12_TEXTURE_DATA_PITCH_ALIGNMENT == 0 && "Row pitch must be 256-aligned");
        assert(dstBuf.offset % D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT == 0 && "Buffer offset must be 512-aligned");

        D3D12_TEXTURE_COPY_LOCATION src;
        src.pResource = srcTex.texture->DX_GetResource();
        src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        src.SubresourceIndex = Util::CalcSubresource(*srcTex.texture, srcTex.subresourceRange);

        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint{};
        footprint.Offset = dstBuf.offset;
        footprint.Footprint.Width = srcTex.size.x;
        footprint.Footprint.Height = srcTex.size.y;
        footprint.Footprint.Depth = srcTex.size.z;
        footprint.Footprint.Format = Util::ShiftToDX12TextureFormat(srcTex.texture->GetFormat());
        footprint.Footprint.RowPitch = srcTex.bufferRowPitch;

        D3D12_TEXTURE_COPY_LOCATION dst{};
        dst.pResource = dstBuf.buffer->DX_GetResource();
        dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        dst.PlacedFootprint = footprint;

        const D3D12_BOX box{
            .left = UINT(srcTex.offset.x), .top = UINT(srcTex.offset.y), .front = UINT(srcTex.offset.z),
            .right = srcTex.offset.x + srcTex.size.x, .bottom = srcTex.offset.y + srcTex.size.y, .back = srcTex.offset.z + srcTex.size.z,
        };
        m_commandList->CopyTextureRegion(&dst, 0, 0, 0, &src, &box);
    }
    void CommandBuffer::BufferBarrier(const BufferOpDescriptor& buffer, uint64_t size, const MemoryDependency& dependency) const {
        //! Upload/readback heaps have one fixed state for life, D3D12 forbids barriers on them
        //! TODO: [COMSPECT] These get initialized with the legacy barrier state if they have an upload or readback heap which the 3 below have
        const EBufferType type = buffer.buffer->GetType();
        if (type == EBufferType::Staging || type == EBufferType::Uniform || type == EBufferType::Readback) {
            return;
        }

        D3D12_BUFFER_BARRIER barrier{};
        barrier.SyncBefore = Util::ShiftToDX12SyncBefore(dependency.srcStage);
        barrier.SyncAfter = Util::ShiftToDX12SyncAfter(dependency.dstStage);
        barrier.AccessBefore = Util::ShiftToDX12BarrierAccess(dependency.srcAccess);
        barrier.AccessAfter = Util::ShiftToDX12BarrierAccess(dependency.dstAccess);
        barrier.pResource = buffer.buffer->DX_GetResource();
        barrier.Offset = buffer.offset;
        barrier.Size = size;

        D3D12_BARRIER_GROUP group{};
        group.Type                = D3D12_BARRIER_TYPE_BUFFER;
        group.NumBarriers         = 1;
        group.pBufferBarriers    = &barrier;

        m_commandList->Barrier(1, &group);
    }

    void CommandBuffer::BindVertexBuffer(const Pipeline& pipeline, const BufferOpDescriptor& buffer, uint32_t bindIdx) const {
        BufferOpDescriptor buff = buffer;
        BindVertexBuffers(pipeline, {&buff, 1}, bindIdx);
    }
    void CommandBuffer::BindVertexBuffers(const Pipeline& pipeline, std::span<BufferOpDescriptor> buffers, uint32_t firstBind) const {
        assert(buffers.size() <= D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT);
        const auto& bindings = pipeline.GetDescriptor().vertexConfig.vertexBindings;
        std::array<D3D12_VERTEX_BUFFER_VIEW, D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT> views;

        for (uint32_t i = 0; i < buffers.size(); ++i) {
            //! No errror check as it is already done when creating the pipeline, binding either exists, or the application would crash at pipeline creation
            const auto binding = std::ranges::find(bindings, firstBind + i, &PipelineDescriptor::VertexConfig::VertexBindingDesc::binding);
            const auto& [buffer, offset] = buffers[i];
            views[i] = {
                .BufferLocation = buffer->DX_GetResource()->GetGPUVirtualAddress() + offset,
                .SizeInBytes = static_cast<UINT>(buffer->GetSize() - offset),
                .StrideInBytes = binding->stride
            };
        }
        m_commandList->IASetVertexBuffers(firstBind, static_cast<UINT>(buffers.size()), views.data());
    }

    void CommandBuffer::BindIndexBuffer(const BufferOpDescriptor& buffer, EIndexSize indexSize) const {
        const auto ToIndexFormat = [](EIndexSize size) {
            switch (size) {
                case EIndexSize::UInt16: return DXGI_FORMAT_R16_UINT;
                case EIndexSize::UInt32: return DXGI_FORMAT_R32_UINT;
                default:                 return DXGI_FORMAT_UNKNOWN; //! DX12 has no 8-bit indices
            }
        };

        D3D12_INDEX_BUFFER_VIEW view;
        view.BufferLocation = buffer.buffer->DX_GetResource()->GetGPUVirtualAddress() + buffer.offset;
        view.Format = ToIndexFormat(indexSize);
        view.SizeInBytes = static_cast<UINT>(buffer.buffer->GetSize() - buffer.offset);
        m_commandList->IASetIndexBuffer(&view);
    }
    void CommandBuffer::BindGraphicsPipeline(const Pipeline& pipeline) const {
        m_commandList->IASetPrimitiveTopology(Util::ShiftToDX12PrimitiveTopology(pipeline.m_descriptor.topology));
        m_commandList->SetGraphicsRootSignature(pipeline.m_rootSignature.Get());
        m_commandList->SetPipelineState(pipeline.m_pso.Get());
    }
    void CommandBuffer::SetPushConstants(const Pipeline& pipeline, const void* data, uint32_t size, uint32_t offset) const { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::BindResourceSet(const Pipeline& pipeline, uint32_t setIdx, const ResourceSet& set) const { SRHI_NOT_IMPLEMENTED(); }

    void CommandBuffer::BindComputePipeline(const Pipeline& pipeline) const { SRHI_NOT_IMPLEMENTED(); }
    void CommandBuffer::Dispatch(const DispatchConfig& dispatchConf) const { SRHI_NOT_IMPLEMENTED(); }

    void CommandBuffer::DrawIndexed(const DrawIndexedConfig& drawConf) const {
        m_commandList->DrawIndexedInstanced(drawConf.indexCount, drawConf.instanceCount, drawConf.firstIndex, drawConf.vertexOffset, drawConf.instanceCount);
    }
    void CommandBuffer::Draw(const DrawConfig& drawConf) const {
        m_commandList->DrawInstanced(drawConf.vertexCount, drawConf.instanceCount, drawConf.firstVertex, drawConf.firstInstance);
    }

    void CommandBuffer::GenerateMips(Texture& texture, EResourceLayout finalLayout, EPipelineStageFlags finalStage, EFilterMode filter) { SRHI_NOT_IMPLEMENTED(); }

    void CommandBuffer::SetViewport(Viewport viewport) const {
        D3D12_VIEWPORT vp{
            .TopLeftX = viewport.x,
            .TopLeftY = viewport.y,
            .Width = viewport.width,
            .Height = viewport.height,
            .MinDepth = viewport.minDepth,
            .MaxDepth = viewport.maxDepth,
        };

        m_commandList->RSSetViewports(1, &vp);
    }
    void CommandBuffer::SetScissor(Rect2D scissor) const {
        D3D12_RECT r{
            .left = scissor.offset.x,
            .top = scissor.offset.y,
            .right = (int32_t) scissor.extent.x,
            .bottom = (int32_t) scissor.extent.y,
        };
        m_commandList->RSSetScissorRects(1, &r);
    }

    CommandBuffer::~CommandBuffer() = default;
} // Shift::DX12
