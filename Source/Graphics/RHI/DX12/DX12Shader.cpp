#include "DX12Shader.hpp"

#include "../Common/NotImplemented.hpp"

namespace Shift::DX12 {
    Shader::Shader(const Device* device, std::span<uint8_t> bytecode, const ShaderDescriptor& desc): m_device{device}, m_descriptor{desc} {
        Rebuild(bytecode);
        //! TODO: [CONSPECT]: No Shader module == no debugf name
    }

    void Shader::Rebuild(std::span<uint8_t> bytecode) {
        m_bytecode.assign(bytecode.begin(), bytecode.end());
    }

    Shader::~Shader() = default;
} // Shift::DX12
