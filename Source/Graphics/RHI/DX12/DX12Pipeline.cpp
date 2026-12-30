#include "DX12Pipeline.hpp"

#include "DX12Shader.hpp"
#include "Utility/DX12UtilRHI.hpp"
#include "Utility/DX12UtilCore.hpp"

#include "../Common/NotImplemented.hpp"

namespace Shift::DX12 {
    Pipeline::Pipeline(const Device *device, PipelineDescriptor desc, const std::vector<ShaderStageDesc> &shaders): m_device{device}, m_descriptor{desc} {
        InitInternal(true, shaders);
    }

    bool Pipeline::IsValid() const { return m_pso && m_rootSignature; }
    const PipelineDescriptor& Pipeline::GetDescriptor() const { return m_descriptor; }

    void Pipeline::Rebuild(bool createSignature, std::span<const ShaderStageDesc> stages) {
        if (m_pso == nullptr) {
            m_retiredHandles.push_back(m_pso);
        }
        std::vector<ShaderStageDesc> shaders;
        shaders.assign(stages.begin(), stages.end());
        InitInternal(createSignature, shaders);
    }

    void Pipeline::ReleaseRetired() {
        if (m_retiredHandles.empty()) { return; }
        m_retiredHandles.erase(m_retiredHandles.begin());
    }

    Pipeline::~Pipeline() = default;

    void Pipeline::InitInternal(bool createSignature, const std::vector<ShaderStageDesc> &shaders) {
        struct SetRanges { std::vector<D3D12_DESCRIPTOR_RANGE1> resources, samplers; };
        std::vector<SetRanges> sets(m_descriptor.descriptorLayouts.size());
        std::vector<D3D12_ROOT_PARAMETER1> params;
        m_setParams.assign(m_descriptor.descriptorLayouts.size(), {});

        //! FIRST so that the index is 0, as is in the COnstants::
        if (m_descriptor.pushConstants) {
            params.push_back(D3D12_ROOT_PARAMETER1{
                .ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS,
                .Constants = {.ShaderRegister = Constants::ROOT_CONSTANT_REGISTER, .RegisterSpace = 0, .Num32BitValues = m_descriptor.pushConstants->size / 4},
                .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL
            });
        }

        for (uint32_t i = 0; i < m_descriptor.descriptorLayouts.size(); ++i) {
            for (auto& range: m_descriptor.descriptorLayouts[i].bindings) {
                if (range.isBindless) { continue; }
                D3D12_DESCRIPTOR_RANGE1 r{
                    .RangeType = Util::ShiftToDX12BindingType(range.type, range.writable),
                    .NumDescriptors = range.count,
                    .BaseShaderRegister = range.binding,
                    .RegisterSpace = i,
                    .Flags = (range.updateAfterBind) ? D3D12_DESCRIPTOR_RANGE_FLAG_DESCRIPTORS_VOLATILE : D3D12_DESCRIPTOR_RANGE_FLAG_NONE,
                    //! TODO: [CONSPECT] "APPEND == Put this range right after the prev one in the table", you don't want to do that if u overlap ranges which is sometimes used for bindless (or unbounded range)
                    .OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND
                };
                const bool isSampler = r.RangeType == D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
                (isSampler ? sets[i].samplers : sets[i].resources).push_back(std::move(r));
            }
            if (!sets[i].resources.empty()) {
                D3D12_ROOT_PARAMETER1 p{
                    .ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
                    .DescriptorTable = {static_cast<UINT>(sets[i].resources.size()), sets[i].resources.data()},
                    .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL //! Cheat lol
                };
                m_setParams[i].resources = static_cast<uint32_t>(params.size());
                params.push_back(std::move(p));
            }

            if (!sets[i].samplers.empty()) {
                D3D12_ROOT_PARAMETER1 p2{
                    .ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
                    .DescriptorTable = {static_cast<UINT>(sets[i].samplers.size()), sets[i].samplers.data()},
                    .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL //! Cheat lol
                };
                m_setParams[i].samplers = static_cast<uint32_t>(params.size());
                params.push_back(std::move(p2));
            }
        }

        if (createSignature) {
            D3D12_VERSIONED_ROOT_SIGNATURE_DESC rsDesc{
                .Version = D3D_ROOT_SIGNATURE_VERSION_1_1,
                .Desc_1_1 = {
                    .NumParameters = static_cast<UINT>(params.size()),
                    .pParameters = params.data(),
                    .Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT |
                             D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED |
                             D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED
                }
            };
            m_rootSignature = m_device->CreateRootSignature(rsDesc);
            Util::SetDX12ObjectName(m_rootSignature.Get(), m_descriptor.name + "_layout");
        }


        if (shaders.size() == 1 && shaders.front().type == EShaderType::Compute) {
            InitCompute(shaders);
        } else {
            InitGraphics(shaders);
        }

        Util::SetDX12ObjectName(m_pso.Get(), m_descriptor.name);
    }

    void Pipeline::InitGraphics(const std::vector<ShaderStageDesc> &shaders) {
        std::optional<Shader*> vs;
        std::optional<Shader*> hs;
        std::optional<Shader*> ds;
        std::optional<Shader*> gs;
        std::optional<Shader*> ps;

        for (auto &desc: shaders) {
            switch (desc.handle->GetType()) {
                case EShaderType::Vertex:
                    vs = desc.handle;
                    break;
                case EShaderType::TesselationControl:
                    hs = desc.handle;
                    break;
                case EShaderType::TesselationEvaluation:
                    ds = desc.handle;
                    break;
                case EShaderType::Geometry:
                    gs = desc.handle;
                    break;
                case EShaderType::Fragment:
                    ps = desc.handle;
                    break;
                default:
                    break;
            }
        }

        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
        std::vector<D3D12_INPUT_ELEMENT_DESC> inputElements;
        inputElements.reserve(m_descriptor.vertexConfig.attributeDescs.size());

        for (const auto& attribute: m_descriptor.vertexConfig.attributeDescs) {
            const auto& bindings = m_descriptor.vertexConfig.vertexBindings;
            const auto binding = std::ranges::find(bindings, attribute.binding, &PipelineDescriptor::VertexConfig::VertexBindingDesc::binding);
            if (binding == bindings.end()) {
                SRHI_LOG(Error, "Vertex attribute {} uses binding {}, which is not declared!", attribute.location, attribute.binding);
                return;
            }

            inputElements.push_back(D3D12_INPUT_ELEMENT_DESC{
                .SemanticName = "TEXCOORD", //! LOCATION == Texcoord N
                .SemanticIndex = attribute.location,
                .Format = Util::ShiftToDX12VertexFormat(attribute.format),
                .InputSlot = attribute.binding,
                .AlignedByteOffset = attribute.offset,
                .InputSlotClass = Util::ShiftToDX12VertexInputRate(binding->inputRate),
                .InstanceDataStepRate = binding->inputRate == EVertexInputRate::PerInstance ? 1u : 0u
            });
        }

        psoDesc.InputLayout = {inputElements.data(), static_cast<UINT>(inputElements.size())};
        psoDesc.pRootSignature = m_rootSignature.Get();
        if (vs) { psoDesc.VS = (*vs)->DX_GetBytecode(); }
        if (ds) { psoDesc.DS = (*ds)->DX_GetBytecode(); }
        if (hs) { psoDesc.HS = (*hs)->DX_GetBytecode(); }
        if (gs) { psoDesc.GS = (*gs)->DX_GetBytecode(); }
        if (ps) { psoDesc.PS = (*ps)->DX_GetBytecode(); }

        psoDesc.RasterizerState = Util::ShiftToDX12RasterizerState(m_descriptor.rasterizerStateDesc);
        psoDesc.BlendState = Util::ShiftToDX12ColorBlendConfig(m_descriptor.colorBlendConfig);
        psoDesc.DepthStencilState = Util::ShiftToDX12DepthStencilConfig(m_descriptor.depthStencilConfig);
        psoDesc.SampleMask = UINT_MAX; //! TODO [FEATURE] MSAA support
        psoDesc.SampleDesc.Count = 1;
        psoDesc.PrimitiveTopologyType = Util::ShiftToDX12PrimitiveTopologyType(m_descriptor.topology);

        const auto& attachments = m_descriptor.colorBlendConfig.attachments;
        psoDesc.NumRenderTargets = static_cast<UINT>(attachments.size());
        for (size_t i = 0; i < attachments.size(); ++i) {
            psoDesc.RTVFormats[i] = Util::ShiftToDX12TextureFormat(attachments[i].format);
        }
        psoDesc.DSVFormat = Util::ShiftToDX12TextureFormat(m_descriptor.depthStencilConfig.depthFormat);

        m_pso = m_device->CreateGraphicsPipelineState(psoDesc);
    }

    void Pipeline::InitCompute(const std::vector<ShaderStageDesc> &shaders) {
        D3D12_COMPUTE_PIPELINE_STATE_DESC desc{};
        desc.pRootSignature = m_rootSignature.Get();
        desc.CS = shaders.front().handle->DX_GetBytecode();
        desc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE; //! TODO: [FEATURE]: Explore debug

        m_pso = m_device->CreateComputePipelineState(desc);
    }
} // Shift::DX12
