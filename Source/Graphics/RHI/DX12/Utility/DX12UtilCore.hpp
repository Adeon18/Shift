//
// Created by ade0n on 11/28/2026.
//

#ifndef SHIFT_DX12UTILCORE_HPP
#define SHIFT_DX12UTILCORE_HPP

#include "../DX12Include.hpp"
#include <string>

namespace Shift::DX12::Util {
    //! Shamelessly stolen from DX12 samples because I could not be bothered
    ComPtr<IDXGIAdapter3> GetHardwareAdapter(IDXGIFactory6* pFactory);

    std::wstring DXStrToWide(std::string_view text);

    void SetDX12ObjectName(ID3D12Object* p, std::string_view name);
}

#endif //SHIFT_DX12UTILCORE_HPP