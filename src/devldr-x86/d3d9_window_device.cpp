#include "desktop_window.hpp"

#include <utility>

namespace devldr {

// 0x44E7B0
D3D9WindowDevice::~D3D9WindowDevice() {
    if (auto* old = std::exchange(device, nullptr))
        old->Release();
    if (auto* old = std::exchange(d3d, nullptr))
        old->Release();
}

// 0x44E820
HRESULT D3D9WindowDevice::BeginFrame() {
    const HRESULT result = device->BeginScene();
    if (result != D3D_OK)
        return result;
    device->Clear(0, nullptr, D3DCLEAR_TARGET, 0, 1.0f, 0);
    return D3D_OK;
}

// 0x44E860
HRESULT D3D9WindowDevice::Create(HWND hwnd) {
    if (auto* old = std::exchange(d3d, nullptr))
        old->Release();

    const HRESULT result = Direct3DCreate9Ex(D3D_SDK_VERSION, &d3d);
    if (result != D3D_OK)
        return result;

    parameters = {};
    parameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
    parameters.hDeviceWindow = hwnd;
    parameters.Windowed = TRUE;
    parameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

    DWORD qualityLevels = 0;
    if (d3d->CheckDeviceMultiSampleType(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL,
                                        D3DFMT_A8R8G8B8, TRUE,
                                        D3DMULTISAMPLE_NONMASKABLE, &qualityLevels) == D3D_OK) {
        parameters.MultiSampleType = D3DMULTISAMPLE_NONMASKABLE;
        parameters.MultiSampleQuality = qualityLevels - 1;
    }

    if (auto* old = std::exchange(device, nullptr))
        old->Release();
    return d3d->CreateDeviceEx(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd,
                               D3DCREATE_HARDWARE_VERTEXPROCESSING, &parameters,
                               nullptr, &device);
}

// 0x44E970
HRESULT D3D9WindowDevice::Present() {
    device->EndScene();
    return device->PresentEx(nullptr, nullptr, nullptr, nullptr, 0);
}

// 0x44E9A0
HRESULT D3D9WindowDevice::Reset() {
    return device->Reset(&parameters);
}

} // namespace devldr
