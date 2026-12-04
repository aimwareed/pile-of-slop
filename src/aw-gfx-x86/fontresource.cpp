#include "fontresource.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace aw::gfx {

FontResource::FontResource(const void* data, unsigned int size) {
    DWORD numFonts = 0;
    m_fontHandle = AddFontMemResourceEx(const_cast<void*>(data), size, nullptr, &numFonts);
}

FontResource::~FontResource() {
    if (m_fontHandle) {
        RemoveFontMemResourceEx(static_cast<HANDLE>(m_fontHandle));
        m_fontHandle = nullptr;
    }
}

} // namespace aw::gfx
