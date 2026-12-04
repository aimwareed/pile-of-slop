#pragma once

#include "resource.hpp"

namespace aw::gfx {

class FontResource : public Resource<FontResource> {
public:
    static constexpr unsigned int kType = 513216532u;

    FontResource(const void* data, unsigned int size);
    ~FontResource() override;


private:
    void* m_fontHandle = nullptr;
};

} // namespace aw::gfx
