#pragma once

#include "resource.hpp"

namespace aw::gfx {

class Texture : public Resource<Texture> {
public:
    static constexpr unsigned int kType = 1082126134u;

    Texture(unsigned int width, unsigned int height, unsigned int mipLevels);
    ~Texture() override;

    virtual void Upload() = 0;
    virtual void UploadLevel(unsigned int level, const unsigned char* data, unsigned int width, unsigned int height) = 0;
    virtual void Free() = 0;
    virtual bool IsRaw();

    void GenerateMipMaps(const unsigned char* baseLevelData);
    unsigned char* Lock();
    void QueueUpdate(const unsigned char* data);
    void Unlock();

    unsigned int GetWidth() const { return m_width; }
    unsigned int GetHeight() const { return m_height; }
    unsigned int GetMipLevels() const { return m_mipLevels; }
    bool IsDirty() const { return m_dirty; }

protected:
    unsigned int m_width = 0;
    unsigned int m_height = 0;
    unsigned int m_mipLevels = 0;
    unsigned char* m_pixels = nullptr;
    bool m_dirty = false;
};

} // namespace aw::gfx
