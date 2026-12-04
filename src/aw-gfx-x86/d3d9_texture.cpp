#include "d3d9_texture.hpp"
#include "DDSTextureLoader9.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>

#include <utility>

namespace aw::gfx {

D3D9RawTexture::D3D9RawTexture(unsigned int width, unsigned int height, unsigned int mipLevels)
    : Texture(width, height, mipLevels) {}

D3D9RawTexture::~D3D9RawTexture() {
    if (m_rawTex) {
        m_rawTex->Release();
        m_rawTex = nullptr;
    }
}

void D3D9RawTexture::AttachTexture(IDirect3DTexture9* texture) {
    if (m_rawTex != texture) {
        if (texture) {
            texture->AddRef();
        }
        IDirect3DTexture9* old = m_rawTex;
        m_rawTex = texture;
        if (old) {
            old->Release();
        }
    }
}

void D3D9RawTexture::Free() {}

bool D3D9RawTexture::IsRaw() {
    return true;
}

void D3D9RawTexture::Upload() {}

void D3D9RawTexture::UploadLevel(
    unsigned int /*level*/,
    const unsigned char* /*data*/,
    unsigned int /*width*/,
    unsigned int /*height*/) {}

D3D9Texture::D3D9Texture(unsigned int width, unsigned int height, unsigned int mipLevels)
    : Texture(width, height, mipLevels) {}

D3D9Texture::~D3D9Texture() {
    if (m_d3dTex) {
        m_d3dTex->Release();
        m_d3dTex = nullptr;
    }
}

void D3D9Texture::AttachDevice(IDirect3DDevice9* device) {
    m_device = device;
}

void D3D9Texture::Free() {
    if (m_d3dTex) {
        m_d3dTex->Release();
        m_d3dTex = nullptr;
    }
    m_dirty = true;
}

void D3D9Texture::LoadFromDDS(std::vector<unsigned char>&& ddsBytes) {
    m_ddsData = std::move(ddsBytes);
    m_dirty = true;
}

void D3D9Texture::Upload() {
    if (m_ddsData.empty()) {
        if (!m_d3dTex) {
            const HRESULT hr = m_device->CreateTexture(
                m_width,
                m_height,
                m_mipLevels,
                512u, // D3DUSAGE_AUTOGENMIPMAP? Binary passes 512 (0x200)
                D3DFMT_A8R8G8B8,
                D3DPOOL_DEFAULT,
                &m_d3dTex,
                nullptr);
            if (FAILED(hr) && m_d3dTex) {
                m_d3dTex->Release();
                m_d3dTex = nullptr;
            }
        }
        if (m_d3dTex) {
            UploadLevel(0u, m_pixels, m_width, m_height);
            if (m_mipLevels > 1u) {
                GenerateMipMaps(m_pixels);
            }
        }
    } else {
        if (m_d3dTex) {
            m_d3dTex->Release();
            m_d3dTex = nullptr;
        }
        const bool genMips = m_mipLevels > 1u;
        const HRESULT hr = DirectX::CreateDDSTextureFromMemory(
            m_device,
            m_ddsData.data(),
            static_cast<unsigned int>(m_ddsData.size()),
            &m_d3dTex,
            genMips);
        if (FAILED(hr)) {
            if (m_d3dTex) {
                m_d3dTex->Release();
                m_d3dTex = nullptr;
            }
        } else {
            D3DSURFACE_DESC desc{};
            m_d3dTex->GetLevelDesc(0u, &desc);
            m_width = desc.Width;
            m_height = desc.Height;
        }
    }
    m_dirty = false;
}

void D3D9Texture::UploadLevel(
    unsigned int level,
    const unsigned char* data,
    unsigned int width,
    unsigned int height) {
    D3DLOCKED_RECT locked{};
    if (FAILED(m_d3dTex->LockRect(level, &locked, nullptr, 0u))) {
        return;
    }

    auto* dstBase = static_cast<unsigned char*>(locked.pBits);
    for (unsigned int y = 0; y < height; ++y) {
        const unsigned char* srcRow = data + (y * width * 4u);
        unsigned char* dstRow = dstBase + (y * static_cast<unsigned int>(locked.Pitch));
        for (unsigned int x = 0; x < width; ++x) {
            dstRow[4u * x + 0u] = srcRow[4u * x + 2u]; // B
            dstRow[4u * x + 1u] = srcRow[4u * x + 1u]; // G
            dstRow[4u * x + 2u] = srcRow[4u * x + 0u]; // R
            dstRow[4u * x + 3u] = srcRow[4u * x + 3u]; // A
        }
    }

    m_d3dTex->UnlockRect(level);
}

} // namespace aw::gfx
