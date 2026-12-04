#include "d3d9_resources.hpp"
#include "d3d9_texture.hpp"

#include <memory>

namespace aw::gfx {

void D3D9Resources::AttachDevice(IDirect3DDevice9* device) {
    m_device = device;
}

ResourceRef<Texture> D3D9Resources::CreateRawTexture(
    unsigned int width,
    unsigned int height,
    unsigned int mipLevels) {
    auto tex = std::make_unique<D3D9RawTexture>(width, height, mipLevels);
    D3D9RawTexture* rawPtr = tex.get();
    rawPtr->AttachResources(this);
    OnResourceCreate(std::move(tex));
    return ResourceRef<Texture>(rawPtr);
}

ResourceRef<Texture> D3D9Resources::CreateTexture(
    unsigned int width,
    unsigned int height,
    unsigned int mipLevels) {
    auto tex = std::make_unique<D3D9Texture>(width, height, mipLevels);
    D3D9Texture* rawPtr = tex.get();
    rawPtr->AttachDevice(m_device);
    rawPtr->AttachResources(this);
    OnResourceCreate(std::move(tex));
    return ResourceRef<Texture>(rawPtr);
}

} // namespace aw::gfx

namespace aw {
template<> gfx::RenderResources* ModuleWithFactory<gfx::RenderResources>::CreateModule() {
    return new gfx::D3D9Resources();
}
}
