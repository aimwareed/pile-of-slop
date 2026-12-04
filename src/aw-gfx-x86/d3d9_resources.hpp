#pragma once

#include "renderresources.hpp"

struct IDirect3DDevice9;

namespace aw::gfx {

class D3D9Resources : public RenderResources {
public:
    void AttachDevice(IDirect3DDevice9* device);
    ResourceRef<Texture> CreateRawTexture(unsigned int width, unsigned int height, unsigned int mipLevels) override;
    ResourceRef<Texture> CreateTexture(unsigned int width, unsigned int height, unsigned int mipLevels) override;

private:
    IDirect3DDevice9* m_device = nullptr;
};

} // namespace aw::gfx
