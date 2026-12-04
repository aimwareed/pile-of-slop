#pragma once

#include "texture.hpp"

#include <vector>

struct IDirect3DDevice9;
struct IDirect3DTexture9;

namespace aw::gfx {

class D3D9RawTexture : public Texture {
public:
    D3D9RawTexture(unsigned int width, unsigned int height, unsigned int mipLevels);
    ~D3D9RawTexture() override;

    void AttachTexture(IDirect3DTexture9* texture);
    void Free() override;
    bool IsRaw() override;
    void Upload() override;
    void UploadLevel(unsigned int level, const unsigned char* data, unsigned int width, unsigned int height) override;

    IDirect3DTexture9* GetTexture() const { return m_rawTex; }

private:
    IDirect3DTexture9* m_rawTex = nullptr;
};

class D3D9Texture : public Texture {
public:
    D3D9Texture(unsigned int width, unsigned int height, unsigned int mipLevels);
    ~D3D9Texture() override;

    void AttachDevice(IDirect3DDevice9* device);
    void Free() override;
    void LoadFromDDS(std::vector<unsigned char>&& ddsBytes);
    void Upload() override;
    void UploadLevel(unsigned int level, const unsigned char* data, unsigned int width, unsigned int height) override;

    IDirect3DTexture9* GetTexture() const { return m_d3dTex; }

private:
    IDirect3DDevice9* m_device = nullptr;
    IDirect3DTexture9* m_d3dTex = nullptr;
    std::vector<unsigned char> m_ddsData;
};

} // namespace aw::gfx
