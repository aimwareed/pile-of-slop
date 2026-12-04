#pragma once

struct IDirect3DDevice9;
struct IDirect3DTexture9;

namespace DirectX {

long CreateDDSTextureFromMemory(
    IDirect3DDevice9* d3dDevice,
    const unsigned char* ddsData,
    unsigned int ddsDataSize,
    IDirect3DTexture9** texture,
    bool generateMips = false);

} // namespace DirectX
