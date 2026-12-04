#include "texture.hpp"
#include "colorimageview.hpp"
#include "renderresources.hpp"

#include <cstring>

namespace aw::gfx {

Texture::Texture(unsigned int width, unsigned int height, unsigned int mipLevels)
    : m_width(width), m_height(height), m_mipLevels(mipLevels), m_dirty(false) {
    const unsigned int byteCount = 4 * width * height;
    m_pixels = new unsigned char[byteCount];
    if (m_pixels) {
        std::memset(m_pixels, 0, byteCount);
    }
}

Texture::~Texture() {
    delete[] m_pixels;
    m_pixels = nullptr;
}

bool Texture::IsRaw() {
    return false;
}

void Texture::GenerateMipMaps(const unsigned char* baseLevelData) {
    unsigned int w = m_width;
    unsigned int h = m_height;

    const unsigned int size0 = 4 * (w >> 1) * (h >> 1);
    auto* buf0 = new unsigned char[size0];
    if (buf0) {
        std::memset(buf0, 0, size0);
    }

    const unsigned int size1 = 4 * (w >> 2) * (h >> 2);
    auto* buf1 = new unsigned char[size1];
    if (buf1) {
        std::memset(buf1, 0, size1);
    }

    unsigned char* bufs[2] = {buf0, buf1};
    int curIdx = 1;

    for (unsigned int level = 1; level < m_mipLevels; ++level) {
        unsigned char* srcData = (level == 1)
            ? const_cast<unsigned char*>(baseLevelData)
            : bufs[curIdx];
        curIdx ^= 1;
        unsigned char* dstData = bufs[curIdx];

        ColorImageView srcView(srcData, static_cast<int>(w), static_cast<int>(h));
        w >>= 1;
        h >>= 1;
        ColorImageView dstView(dstData, static_cast<int>(w), static_cast<int>(h));

        ColorImageView::Downscale2x(&srcView, &dstView);
        UploadLevel(level, dstData, w, h);
    }

    delete[] buf1;
    delete[] buf0;
}

unsigned char* Texture::Lock() {
    GetResources()->LockResources();
    return m_pixels;
}

void Texture::QueueUpdate(const unsigned char* data) {
    GetResources()->LockResources();
    std::memcpy(m_pixels, data, 4 * m_width * m_height);
    m_dirty = true;
    GetResources()->UnlockResources();
}

void Texture::Unlock() {
    m_dirty = true;
    GetResources()->UnlockResources();
}

} // namespace aw::gfx
