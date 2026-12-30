//
// Created by ade0n on 11/28/2026.
//

#ifndef SHIFT_DX12INCLUDE_HPP
#define SHIFT_DX12INCLUDE_HPP

#include <d3d12.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include "D3D12MemAlloc.h"

#include <stdint.h>

namespace Shift::DX12 {
    using Microsoft::WRL::ComPtr;
    namespace Constants {
        static constexpr uint32_t ROOT_CONSTANT_INDEX = 0;
        static constexpr uint32_t ROOT_CONSTANT_REGISTER = 999;
    } // Constants
} // Shift

#endif //SHIFT_DX12INCLUDE_HPP