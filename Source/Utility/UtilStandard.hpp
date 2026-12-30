#ifndef SHIFT_UTILITY_HPP
#define SHIFT_UTILITY_HPP

#include <string>
#include <vector>
#include <fstream>
#include <charconv>
#include <algorithm>
#include <cctype>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace Shift::Util {
    constexpr std::string GetShiftRoot() {
        return std::string{SHIFT_ROOT} + "/";
    }

    constexpr std::string GetShiftShaderBuildDir() {
        return std::string{SHIFT_ROOT} + "/Shaders/Build/";
    }

    constexpr std::string GetShiftShaderRootDir() {
        return std::string{SHIFT_ROOT} + "/Shaders/";
    }

    constexpr std::string GetShiftShaderSrcDir() {
        return std::string{SHIFT_ROOT} + "/Shaders/Source/";
    }

    //! Shader modules the RHI ships
    constexpr std::string GetShiftRHIShaderDir() {
        return std::string{SHIFT_ROOT} + "/Source/Graphics/RHI/Shaders/";
    }

    //! The CPU/GPU shared header directory
    constexpr std::string GetShiftGPUSharedDir() {
        return std::string{SHIFT_ROOT} + "/Source/Graphics/Shared/";
    }

    constexpr std::string NormalizePath(std::string path) {
        std::replace(path.begin(), path.end(), '\\', '/');
        return path;
    }

    constexpr std::string StrToLower(const std::string& str) {
        std::string transformed;
        transformed.resize(str.size());
                std::transform(str.begin(), str.end(), transformed.begin(),
                              [](unsigned char c){ return std::tolower(c); });
        return transformed;
    }

    void StrSplitView(std::string_view str, char delimiter, std::vector<std::string_view> *outTokens);

    inline bool StrToUint32Fast(std::string_view str, uint32_t& outValue)
    {
        auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), outValue);
        return ec == std::errc();
    }

    //! Parsed "major.minor.patch" version
    struct VersionTriple {
        uint32_t uMajor = 1;
        uint32_t uMinor = 0;
        uint32_t uPatch = 0;
    };

    //! Parse a strict "major.minor.patch" version string). Any malformed input falls back to 1.0.0 with a warning
    [[nodiscard]] VersionTriple ParseVersionTriple(std::string_view version);


    //! TODO: Can be optimized!
    [[nodiscard]] std::vector<char> ReadFile(const std::string& filename);

    [[nodiscard]] std::string GetDirectoryFromPath(const std::string& path);
} // Shift::Util

#endif //SHIFT_UTILITY_HPP