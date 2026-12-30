#ifndef SHIFT_DX12SHADER_HPP
#define SHIFT_DX12SHADER_HPP

#include <cstdint>
#include <span>

#include "DX12Device.hpp"
#include "../Common/Shader.hpp"

namespace Shift::DX12 {
    class Shader {
        friend Pipeline;
    public:
        Shader(const Device* device, std::span<uint8_t> bytecode, const ShaderDescriptor& desc);

        [[nodiscard]] bool IsValid() const { return !m_bytecode.empty(); }
        [[nodiscard]] EShaderType GetType() const { return m_descriptor.type; }
        [[nodiscard]] const ShaderDescriptor& GetDesc() const { return m_descriptor; }

        void Rebuild(std::span<uint8_t> bytecode);

        ~Shader();
    private:
        D3D12_SHADER_BYTECODE DX_GetBytecode() const {
            return { m_bytecode.data(), m_bytecode.size() };
        }

        const Device* m_device;
        ShaderDescriptor m_descriptor;

        std::vector<uint8_t> m_bytecode;
    };

    ASSERT_INTERFACE(IShader, Shader);
} // Shift::DX12

#endif //SHIFT_DX12SHADER_HPP
