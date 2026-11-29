//
// Created by ade0n on 11/28/2026.
//

#include "DX12UtilCore.hpp"

namespace Shift::DX12::Util {
    ComPtr<IDXGIAdapter3> GetHardwareAdapter(IDXGIFactory6* pFactory) {
        ComPtr<IDXGIAdapter3> adapter;
        for (
            UINT adapterIndex = 0;
            DXGI_ERROR_NOT_FOUND != pFactory->EnumAdapterByGpuPreference(adapterIndex, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));
            ++adapterIndex)
        {
            DXGI_ADAPTER_DESC1 desc;
            adapter->GetDesc1(&desc);

            if (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
            {
                continue;
            }

            //! Just a check whether the adapter supports features
            if (SUCCEEDED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, _uuidof(ID3D12Device), nullptr)))
            {
                return adapter;
            }
        }
        return {};
    }
} // Shift::DX12::Util