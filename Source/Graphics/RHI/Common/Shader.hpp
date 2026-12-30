//
// Created by otrush on 10/5/2024.
//

#ifndef SHIFT_SHADER_HPP
#define SHIFT_SHADER_HPP

#include <span>
#include <string>
#include <concepts>
#include <type_traits>

#include "Base.hpp"
#include "Types.hpp"

namespace Shift {
    //! 1:1 with Vulkan
    enum class EShaderType: uint8_t {
        Vertex = 1 << 0,
        TesselationControl = 1 << 1,
        TesselationEvaluation = 1 << 2,
        Geometry = 1 << 3,
        Fragment = 1 << 4,
        Compute = 1 << 5,
    };

    static constexpr std::string ShaderTypeToString(EShaderType type) {
        switch (type) {
            case EShaderType::Vertex: return "Vertex";
            case EShaderType::TesselationControl: return "TesselationControl";
            case EShaderType::TesselationEvaluation: return "TesselationEvaluation";
            case EShaderType::Geometry: return "Geometry";
            case EShaderType::Fragment: return "Fragment";
            case EShaderType::Compute: return "Compute";
            default: return "Undefined";
        }
    }

    struct ShaderDescriptor {
        EShaderType type = EShaderType::Fragment;
        //! Only a debug name to the RHI, which takes bytecode
        std::string path = "";
        std::string entry = "main";
    };

    struct ShaderStageDesc {
        //! TODO: [CLEANUP] Type duplication? Type is already in shader
        EShaderType type;
        Shader* handle;
    };

    template<typename Shader>
    concept IShader =
        std::constructible_from<Shader, const Device* , std::span<uint8_t> /*data*/, const ShaderDescriptor&> &&
        !std::is_trivially_destructible_v<Shader> &&
    requires (Shader InputShader, EShaderType type, std::span<uint8_t> bytecode) {
        //! Path and entry name string
        { InputShader.IsValid() } -> std::same_as<bool>;
        { CONCEPT_CONST_VAR(Shader, InputShader).GetType() } -> std::same_as<EShaderType>;
        { CONCEPT_CONST_VAR(Shader, InputShader).GetDesc() } -> std::same_as<const ShaderDescriptor&>;
        { InputShader.Rebuild(bytecode) } -> std::same_as<void>;
    };
} // Shift

#endif //SHIFT_SHADER_HPP
