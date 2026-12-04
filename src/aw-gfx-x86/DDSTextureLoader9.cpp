#include "DDSTextureLoader9.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <d3d9.h>

#include <algorithm>
#include <cstdint>
#include <cstring>

namespace {

#pragma pack(push, 1)
struct DDS_PIXELFORMAT {
    uint32_t size;
    uint32_t flags;
    uint32_t fourCC;
    uint32_t RGBBitCount;
    uint32_t RBitMask;
    uint32_t GBitMask;
    uint32_t BBitMask;
    uint32_t ABitMask;
};

struct DDS_HEADER {
    uint32_t size;
    uint32_t flags;
    uint32_t height;
    uint32_t width;
    uint32_t pitchOrLinearSize;
    uint32_t depth;
    uint32_t mipMapCount;
    uint32_t reserved1[11];
    DDS_PIXELFORMAT ddspf;
    uint32_t caps;
    uint32_t caps2;
    uint32_t caps3;
    uint32_t caps4;
    uint32_t reserved2;
};
#pragma pack(pop)

constexpr uint32_t kDdsMagic = 0x20534444u; // "DDS "
constexpr uint32_t kDx10FourCC = 0x30315844u; // "DX10"

unsigned int BitsPerPixel(D3DFORMAT fmt) {
    switch (fmt) {
    case D3DFMT_R8G8B8:
        return 24;
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_A2B10G10R10:
    case D3DFMT_A8B8G8R8:
    case D3DFMT_X8B8G8R8:
    case D3DFMT_G16R16:
    case D3DFMT_A2R10G10B10:
    case D3DFMT_X8L8V8U8:
    case D3DFMT_Q8W8V8U8:
    case D3DFMT_V16U16:
    case D3DFMT_A2W10V10U10:
    case D3DFMT_D32:
    case D3DFMT_D24S8:
    case D3DFMT_D24X8:
    case D3DFMT_D24X4S4:
    case D3DFMT_D32F_LOCKABLE:
    case D3DFMT_D24FS8:
    case D3DFMT_D32_LOCKABLE:
    case D3DFMT_INDEX32:
    case D3DFMT_G16R16F:
    case D3DFMT_R32F:
        return 32;
    case D3DFMT_R5G6B5:
    case D3DFMT_X1R5G5B5:
    case D3DFMT_A1R5G5B5:
    case D3DFMT_A4R4G4B4:
    case D3DFMT_A8R3G3B2:
    case D3DFMT_X4R4G4B4:
    case D3DFMT_A8L8:
    case D3DFMT_V8U8:
    case D3DFMT_L6V5U5:
    case D3DFMT_L16:
    case D3DFMT_R16F:
    case D3DFMT_D16:
    case D3DFMT_D16_LOCKABLE:
    case D3DFMT_D15S1:
    case D3DFMT_INDEX16:
    case D3DFMT_UYVY:
    case D3DFMT_YUY2:
    case D3DFMT_R8G8_B8G8:
    case D3DFMT_G8R8_G8B8:
    case D3DFMT_CxV8U8:
        return 16;
    case D3DFMT_R3G3B2:
    case D3DFMT_A8:
    case D3DFMT_A8P8:
    case D3DFMT_S8_LOCKABLE:
    case MAKEFOURCC('A', 'I', '4', '4'):
    case MAKEFOURCC('I', 'A', '4', '4'):
    case D3DFMT_P8:
    case D3DFMT_L8:
    case D3DFMT_A4L4:
    case D3DFMT_DXT2:
    case D3DFMT_DXT3:
    case D3DFMT_DXT4:
    case D3DFMT_DXT5:
        return 8;
    case D3DFMT_DXT1:
        return 4;
    case D3DFMT_A1:
        return 1;
    case MAKEFOURCC('Y', 'V', '1', '2'):
        return 12;
    case D3DFMT_A16B16G16R16:
    case D3DFMT_Q16W16V16U16:
    case D3DFMT_A16B16G16R16F:
    case D3DFMT_G32R32F:
        return 64;
    case D3DFMT_A32B32G32R32F:
        return 128;
    default:
        return 0;
    }
}

#define ISBITMASK(r, g, b, a) \
    (ddpf.RBitMask == (r) && ddpf.GBitMask == (g) && ddpf.BBitMask == (b) && ddpf.ABitMask == (a))

D3DFORMAT GetD3D9Format(const DDS_PIXELFORMAT& ddpf) {
    if (ddpf.flags & 0x00000040u) { // DDS_RGB
        switch (ddpf.RGBBitCount) {
        case 32:
            if (ISBITMASK(0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0xFF000000u)) return D3DFMT_A8R8G8B8;
            if (ISBITMASK(0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0x00000000u)) return D3DFMT_X8R8G8B8;
            if (ISBITMASK(0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0xFF000000u)) return D3DFMT_A8B8G8R8;
            if (ISBITMASK(0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0x00000000u)) return D3DFMT_X8B8G8R8;
            if (ISBITMASK(0x3FF00000u, 0x000FFC00u, 0x000003FFu, 0xC0000000u)) return D3DFMT_A2B10G10R10;
            if (ISBITMASK(0x000003FFu, 0x000FFC00u, 0x3FF00000u, 0xC0000000u)) return D3DFMT_A2R10G10B10;
            if (ISBITMASK(0x0000FFFFu, 0xFFFF0000u, 0x00000000u, 0x00000000u)) return D3DFMT_G16R16;
            if (ISBITMASK(0xFFFFFFFFu, 0x00000000u, 0x00000000u, 0x00000000u)) return D3DFMT_R32F;
            break;
        case 24:
            if (ISBITMASK(0x00FF0000u, 0x0000FF00u, 0x000000FFu, 0x00000000u)) return D3DFMT_R8G8B8;
            break;
        case 16:
            if (ISBITMASK(0xF800u, 0x07E0u, 0x001Fu, 0x0000u)) return D3DFMT_R5G6B5;
            if (ISBITMASK(0x7C00u, 0x03E0u, 0x001Fu, 0x8000u)) return D3DFMT_A1R5G5B5;
            if (ISBITMASK(0x7C00u, 0x03E0u, 0x001Fu, 0x0000u)) return D3DFMT_X1R5G5B5;
            if (ISBITMASK(0x0F00u, 0x00F0u, 0x000Fu, 0xF000u)) return D3DFMT_A4R4G4B4;
            if (ISBITMASK(0x0F00u, 0x00F0u, 0x000Fu, 0x0000u)) return D3DFMT_X4R4G4B4;
            if (ISBITMASK(0x00E0u, 0x001Cu, 0x0003u, 0xFF00u)) return D3DFMT_A8R3G3B2;
            if (ISBITMASK(0xFFFFu, 0x0000u, 0x0000u, 0x0000u)) return D3DFMT_L16;
            if (ISBITMASK(0x00FFu, 0x0000u, 0x0000u, 0xFF00u)) return D3DFMT_A8L8;
            break;
        case 8:
            if (ISBITMASK(0x00E0u, 0x001Cu, 0x0003u, 0x0000u)) return D3DFMT_R3G3B2;
            if (ISBITMASK(0x00FFu, 0x0000u, 0x0000u, 0x0000u)) return D3DFMT_L8;
            break;
        }
    } else if (ddpf.flags & 0x00020000u) { // DDS_LUMINANCE
        if (ddpf.RGBBitCount == 8) {
            if (ISBITMASK(0x000000FFu, 0, 0, 0)) return D3DFMT_L8;
            if (ISBITMASK(0x0000000Fu, 0, 0, 0x000000F0u)) return D3DFMT_A4L4;
            if (ISBITMASK(0x000000FFu, 0, 0, 0x0000FF00u)) return D3DFMT_A8L8;
        } else if (ddpf.RGBBitCount == 16) {
            if (ISBITMASK(0x0000FFFFu, 0, 0, 0)) return D3DFMT_L16;
            if (ISBITMASK(0x000000FFu, 0, 0, 0x0000FF00u)) return D3DFMT_A8L8;
        }
    } else if (ddpf.flags & 0x00000002u) { // DDS_ALPHA
        if (ddpf.RGBBitCount == 8) return D3DFMT_A8;
    } else if (ddpf.flags & 0x00080000u) { // DDS_BUMPDUDV
        if (ddpf.RGBBitCount == 16 && ISBITMASK(0x00FFu, 0xFF00u, 0, 0)) return D3DFMT_V8U8;
        if (ddpf.RGBBitCount == 32) {
            if (ISBITMASK(0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0xFF000000u)) return D3DFMT_Q8W8V8U8;
            if (ISBITMASK(0x0000FFFFu, 0xFFFF0000u, 0, 0)) return D3DFMT_V16U16;
            if (ISBITMASK(0x3FF00000u, 0x000FFC00u, 0x000003FFu, 0xC0000000u)) return D3DFMT_A2W10V10U10;
        }
    } else if (ddpf.flags & 0x00040000u) { // DDS_BUMPLUMINANCE
        if (ddpf.RGBBitCount == 16 && ISBITMASK(0x001Fu, 0x03E0u, 0xFC00u, 0)) return D3DFMT_L6V5U5;
        if (ddpf.RGBBitCount == 32 && ISBITMASK(0x000000FFu, 0x0000FF00u, 0x00FF0000u, 0)) return D3DFMT_X8L8V8U8;
    } else if (ddpf.flags & 0x00000004u) { // DDS_FOURCC
        switch (ddpf.fourCC) {
        case D3DFMT_DXT1:
        case D3DFMT_DXT2:
        case D3DFMT_DXT3:
        case D3DFMT_DXT4:
        case D3DFMT_DXT5:
        case D3DFMT_R8G8_B8G8:
        case D3DFMT_G8R8_G8B8:
        case D3DFMT_UYVY:
        case D3DFMT_YUY2:
        case D3DFMT_A16B16G16R16:
        case D3DFMT_Q16W16V16U16:
        case D3DFMT_R16F:
        case D3DFMT_G16R16F:
        case D3DFMT_A16B16G16R16F:
        case D3DFMT_R32F:
        case D3DFMT_G32R32F:
        case D3DFMT_A32B32G32R32F:
        case D3DFMT_CxV8U8:
            return static_cast<D3DFORMAT>(ddpf.fourCC);
        }
    }
    return D3DFMT_UNKNOWN;
}
#undef ISBITMASK

HRESULT GetSurfaceInfo(
    unsigned int width,
    unsigned int height,
    D3DFORMAT fmt,
    unsigned int* outNumBytes,
    unsigned int* outRowBytes,
    unsigned int* outNumRows) {
    uint64_t numBytes = 0;
    uint64_t rowBytes = 0;
    uint64_t numRows = 0;

    bool bc = false;
    bool packed = false;
    uint32_t bpe = 0;

    switch (fmt) {
    case D3DFMT_DXT1:
        bc = true;
        bpe = 8;
        break;
    case D3DFMT_DXT2:
    case D3DFMT_DXT3:
    case D3DFMT_DXT4:
    case D3DFMT_DXT5:
        bc = true;
        bpe = 16;
        break;
    case D3DFMT_R8G8_B8G8:
    case D3DFMT_G8R8_G8B8:
    case D3DFMT_UYVY:
    case D3DFMT_YUY2:
        packed = true;
        bpe = 4;
        break;
    default:
        break;
    }

    if (bc) {
        uint64_t numBlocksWide = width > 0 ? std::max<uint64_t>(1, (uint64_t(width) + 3) / 4) : 0;
        uint64_t numBlocksHigh = height > 0 ? std::max<uint64_t>(1, (uint64_t(height) + 3) / 4) : 0;
        rowBytes = numBlocksWide * bpe;
        numRows = numBlocksHigh;
        numBytes = rowBytes * numRows;
    } else if (packed) {
        rowBytes = ((uint64_t(width) + 1) >> 1) * bpe;
        numRows = height;
        numBytes = rowBytes * height;
    } else {
        const unsigned int bpp = BitsPerPixel(fmt);
        if (!bpp) return E_INVALIDARG;
        rowBytes = (uint64_t(width) * bpp + 7) / 8;
        numRows = height;
        numBytes = rowBytes * height;
    }

    if (numBytes > 0xFFFFFFFFull || rowBytes > 0xFFFFFFFFull) {
        return HRESULT_FROM_WIN32(ERROR_ARITHMETIC_OVERFLOW);
    }

    if (outNumBytes) *outNumBytes = static_cast<unsigned int>(numBytes);
    if (outRowBytes) *outRowBytes = static_cast<unsigned int>(rowBytes);
    if (outNumRows) *outNumRows = static_cast<unsigned int>(numRows);
    return S_OK;
}

HRESULT FillVolumeLevels(IDirect3DVolumeTexture9* volume, unsigned int width, unsigned int height,
                         unsigned int depth, unsigned int mipCount, D3DFORMAT format,
                         const unsigned char* source, unsigned int remaining) {
    for (unsigned int level = 0; level < mipCount; ++level) {
        unsigned int sliceBytes, rowBytes, rows;
        HRESULT hr = GetSurfaceInfo(width, height, format, &sliceBytes, &rowBytes, &rows);
        if (FAILED(hr)) return hr;
        if (depth && sliceBytes > remaining / depth) return HRESULT_FROM_WIN32(ERROR_HANDLE_EOF);

        D3DLOCKED_BOX box{};
        if (SUCCEEDED(volume->LockBox(level, &box, nullptr, 0))) {
            auto* slice = static_cast<unsigned char*>(box.pBits);
            for (unsigned int z = 0; z < depth; ++z) {
                auto* dst = slice;
                auto* row = source;
                for (unsigned int y = 0; y < rows; ++y) {
                    memcpy_s(dst, box.RowPitch, row, rowBytes);
                    dst += box.RowPitch;
                    row += rowBytes;
                }
                slice += box.SlicePitch;
                source += sliceBytes;
                remaining -= sliceBytes;
            }
            volume->UnlockBox(level);
        }
        // The source cursor advances only when the level was locked.
        width = std::max(1u, width >> 1);
        height = std::max(1u, height >> 1);
        depth = std::max(1u, depth >> 1);
    }
    return S_OK;
}

HRESULT CreateTextureFromDDS(
    IDirect3DDevice9* device,
    const DDS_HEADER* header,
    const unsigned char* bitData,
    unsigned int bitSize,
    unsigned long usage,
    D3DPOOL pool,
    IDirect3DBaseTexture9** texture,
    bool generateMips) {
    unsigned int width = header->width;
    unsigned int height = header->height;
    unsigned int mipCount = header->mipMapCount ? header->mipMapCount : 1u;
    if (mipCount > 14u) return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);

    const D3DFORMAT fmt = GetD3D9Format(header->ddspf);
    if (fmt == D3DFMT_UNKNOWN || BitsPerPixel(fmt) == 0) {
        return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    }

    if (header->flags & 0x00800000u) { // DDSD_DEPTH
        const unsigned int depth = header->depth;
        if (width > 2048 || height > 2048 || depth > 2048) return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);

        IDirect3DVolumeTexture9* volume = nullptr;
        HRESULT hr = device->CreateVolumeTexture(width, height, depth, mipCount, usage, fmt,
                                                 pool, &volume, nullptr);
        if (FAILED(hr)) return hr;

        IDirect3DVolumeTexture9* upload = volume;
        if (pool == D3DPOOL_DEFAULT) {
            upload = nullptr;
            hr = device->CreateVolumeTexture(width, height, depth, mipCount, 0, fmt,
                                             D3DPOOL_SYSTEMMEM, &upload, nullptr);
        } else {
            upload->AddRef();
        }
        if (SUCCEEDED(hr)) {
            const HRESULT fill = FillVolumeLevels(upload, width, height, depth, mipCount, fmt, bitData, bitSize);
            if (FAILED(fill)) hr = fill;
            else if (pool == D3DPOOL_DEFAULT) hr = device->UpdateTexture(upload, volume);
        }
        if (upload) upload->Release();
        if (FAILED(hr)) volume->Release();
        else *texture = volume;
        return hr;
    }

    if (width > 8192u || height > 8192u) {
        return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    }

    if ((header->caps2 & 0x00000200u) != 0) { // Cubemap
        if (width != height || (header->caps2 & 0x0000FE00u) == 0) {
            return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
        }
        IDirect3DCubeTexture9* cubeTex = nullptr;
        HRESULT hr = device->CreateCubeTexture(width, mipCount, usage, fmt, pool, &cubeTex, nullptr);
        if (FAILED(hr)) return hr;

        IDirect3DCubeTexture9* sysCube = nullptr;
        if (pool == D3DPOOL_DEFAULT) {
            hr = device->CreateCubeTexture(width, mipCount, 0, fmt, D3DPOOL_SYSTEMMEM, &sysCube, nullptr);
            if (FAILED(hr)) {
                cubeTex->Release();
                return hr;
            }
        } else {
            sysCube = cubeTex;
            sysCube->AddRef();
        }

        const unsigned char* src = bitData;
        const unsigned char* end = bitData + bitSize;
        for (unsigned int face = 0; face < 6; ++face) {
            if ((header->caps2 & (0x0400u << face)) == 0) continue;
            unsigned int w = width, h = height;
            for (unsigned int i = 0; i < mipCount; ++i) {
                unsigned int numBytes = 0, rowBytes = 0, numRows = 0;
                GetSurfaceInfo(w, h, fmt, &numBytes, &rowBytes, &numRows);
                if (src + numBytes > end) {
                    sysCube->Release();
                    cubeTex->Release();
                    return HRESULT_FROM_WIN32(ERROR_HANDLE_EOF);
                }
                D3DLOCKED_RECT lr{};
                if (SUCCEEDED(sysCube->LockRect(static_cast<D3DCUBEMAP_FACES>(face), i, &lr, nullptr, 0))) {
                    auto* dst = static_cast<unsigned char*>(lr.pBits);
                    for (unsigned int row = 0; row < numRows; ++row) {
                        memcpy_s(dst, lr.Pitch, src, rowBytes);
                        dst += lr.Pitch;
                        src += rowBytes;
                    }
                    sysCube->UnlockRect(static_cast<D3DCUBEMAP_FACES>(face), i);
                }
                w = std::max(1u, w >> 1);
                h = std::max(1u, h >> 1);
            }
        }

        if (pool == D3DPOOL_DEFAULT) {
            hr = device->UpdateTexture(sysCube, cubeTex);
            if (FAILED(hr)) {
                sysCube->Release();
                cubeTex->Release();
                return hr;
            }
        }
        sysCube->Release();
        *texture = cubeTex;
        return S_OK;
    }

    // 2D texture
    IDirect3DTexture9* tex2d = nullptr;
    const unsigned long texUsage = generateMips ? (usage | D3DUSAGE_AUTOGENMIPMAP) : usage;
    HRESULT hr = device->CreateTexture(width, height, mipCount, texUsage, fmt, pool, &tex2d, nullptr);
    if (FAILED(hr)) return hr;

    IDirect3DTexture9* sysTex = nullptr;
    if (pool == D3DPOOL_DEFAULT) {
        hr = device->CreateTexture(width, height, mipCount, 0, fmt, D3DPOOL_SYSTEMMEM, &sysTex, nullptr);
        if (FAILED(hr)) {
            tex2d->Release();
            return hr;
        }
    } else {
        sysTex = tex2d;
        sysTex->AddRef();
    }

    const unsigned char* src = bitData;
    const unsigned char* end = bitData + bitSize;
    unsigned int w = width, h = height;
    for (unsigned int i = 0; i < mipCount; ++i) {
        unsigned int numBytes = 0, rowBytes = 0, numRows = 0;
        GetSurfaceInfo(w, h, fmt, &numBytes, &rowBytes, &numRows);
        if (src + numBytes > end) {
            sysTex->Release();
            tex2d->Release();
            return HRESULT_FROM_WIN32(ERROR_HANDLE_EOF);
        }
        D3DLOCKED_RECT lr{};
        if (SUCCEEDED(sysTex->LockRect(i, &lr, nullptr, 0))) {
            auto* dst = static_cast<unsigned char*>(lr.pBits);
            for (unsigned int row = 0; row < numRows; ++row) {
                memcpy_s(dst, lr.Pitch, src, rowBytes);
                dst += lr.Pitch;
                src += rowBytes;
            }
            sysTex->UnlockRect(i);
        }
        w = std::max(1u, w >> 1);
        h = std::max(1u, h >> 1);
    }

    if (pool == D3DPOOL_DEFAULT) {
        hr = device->UpdateTexture(sysTex, tex2d);
        if (FAILED(hr)) {
            sysTex->Release();
            tex2d->Release();
            return hr;
        }
    }
    sysTex->Release();
    *texture = tex2d;
    return S_OK;
}

} // namespace

namespace DirectX {

long CreateDDSTextureFromMemory(
    IDirect3DDevice9* d3dDevice,
    const unsigned char* ddsData,
    unsigned int ddsDataSize,
    IDirect3DTexture9** texture,
    bool generateMips) {
    if (texture) {
        *texture = nullptr;
    }
    if (!d3dDevice || !ddsData || !ddsDataSize || !texture) {
        return E_INVALIDARG;
    }
    if (ddsDataSize < sizeof(uint32_t) + sizeof(DDS_HEADER)) {
        return E_FAIL;
    }

    const uint32_t magic = *reinterpret_cast<const uint32_t*>(ddsData);
    if (magic != kDdsMagic) {
        return E_FAIL;
    }

    const auto* header = reinterpret_cast<const DDS_HEADER*>(ddsData + sizeof(uint32_t));
    if (header->size != sizeof(DDS_HEADER) || header->ddspf.size != sizeof(DDS_PIXELFORMAT)) {
        return E_FAIL;
    }
    if ((header->ddspf.flags & 0x04u) && header->ddspf.fourCC == kDx10FourCC) {
        return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    }

    IDirect3DBaseTexture9* baseTex = nullptr;
    const unsigned int offset = sizeof(uint32_t) + sizeof(DDS_HEADER);
    HRESULT hr = CreateTextureFromDDS(
        d3dDevice,
        header,
        ddsData + offset,
        ddsDataSize - offset,
        0,
        D3DPOOL_DEFAULT,
        &baseTex,
        generateMips);

    if (SUCCEEDED(hr) && baseTex) {
        if (baseTex->GetType() == D3DRTYPE_TEXTURE) {
            *texture = static_cast<IDirect3DTexture9*>(baseTex);
            return S_OK;
        }
        baseTex->Release();
        hr = E_FAIL;
    }
    return hr;
}

} // namespace DirectX
