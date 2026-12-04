#include "gdifontrenderer.hpp"
#include "colorimageview.hpp"
#include "../aw-core-x86/allocator.hpp"
#include "../aw-core-x86/string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstring>

namespace aw::gfx {

GdiFontRenderer::~GdiFontRenderer() {
    if (m_font) {
        DeleteObject(static_cast<HGDIOBJ>(m_font));
        m_font = nullptr;
    }
    if (m_dc) {
        DeleteDC(static_cast<HDC>(m_dc));
        m_dc = nullptr;
    }
    if (m_bitmap) {
        DeleteObject(static_cast<HGDIOBJ>(m_bitmap));
        m_bitmap = nullptr;
    }
    if (m_glyphSet) {
        aw::MemFree(m_glyphSet);
        m_glyphSet = nullptr;
    }
}

void GdiFontRenderer::Init(const char* faceName, const FontStyle& style) {
    const DWORD quality = style.antiAliased ? 6u : 3u;
    HFONT hFont = CreateFontA(
        style.height,
        0,
        0,
        0,
        style.weight,
        style.italic ? TRUE : FALSE,
        FALSE,
        FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        quality,
        DEFAULT_PITCH,
        faceName);
    m_font = hFont;

    HDC hdc = CreateCompatibleDC(nullptr);
    m_dc = hdc;
    SelectObject(hdc, hFont);
    SetMapMode(hdc, MM_TEXT);

    const DWORD glyphSetBytes = GetFontUnicodeRanges(hdc, nullptr);
    const DWORD allocBytes = glyphSetBytes > sizeof(GLYPHSET) ? glyphSetBytes : sizeof(GLYPHSET);
    auto* gs = static_cast<GLYPHSET*>(aw::MemAlloc(allocBytes));
    m_glyphSet = gs;
    if (gs) {
        gs->cRanges = 0;
        GetFontUnicodeRanges(hdc, gs);
    }

    unsigned int dibSize = 1;
    const unsigned int targetSize = static_cast<unsigned int>(2 * style.height);
    while (dibSize < targetSize) {
        dibSize *= 2;
    }
    m_dibSize = dibSize;

    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = static_cast<LONG>(dibSize);
    bmi.bmiHeader.biHeight = -static_cast<LONG>(dibSize);
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;

    void* bits = nullptr;
    HBITMAP hBmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    m_bitmap = hBmp;
    m_dibBits = static_cast<unsigned int*>(bits);
    SelectObject(hdc, hBmp);

    SetTextColor(hdc, 0x00FFFFFFu);
    SetBkColor(hdc, 0x00000000u);
    SetTextAlign(hdc, TA_TOP);

    MAT2 mat2{};
    mat2.eM11.value = 1;
    mat2.eM22.value = 1;
    GLYPHMETRICS gm{};
    if (GetGlyphOutlineW(hdc, L'A', GGO_METRICS, &gm, 0, nullptr, &mat2) != GDI_ERROR) {
        m_baselineHeight = static_cast<int>(gm.gmBlackBoxY);
    } else {
        m_baselineHeight = style.height;
    }
}

bool GdiFontRenderer::IsValidGlyph(unsigned int codepoint) {
    const auto* gs = static_cast<const GLYPHSET*>(m_glyphSet);
    if (!gs || gs->cRanges == 0) {
        return false;
    }

    for (DWORD i = 0; i < gs->cRanges; ++i) {
        const WCRANGE& r = gs->ranges[i];
        if (codepoint >= r.wcLow && codepoint < static_cast<unsigned int>(r.wcLow) + r.cGlyphs) {
            return true;
        }
    }
    return false;
}

bool GdiFontRenderer::GetGlyphData(unsigned int codepoint, std::vector<unsigned char>& outRgba, FontGlyph& outGlyph) {
    wchar_t utf16[4]{};
    const unsigned int len = aw::UTF32ToUTF16(static_cast<char32_t>(codepoint), utf16);
    utf16[len] = L'\0';

    std::memset(m_dibBits, 0, 4u * m_dibSize * m_dibSize);

    HDC hdc = static_cast<HDC>(m_dc);
    SIZE textSize{};
    if (!GetTextExtentPoint32W(hdc, utf16, static_cast<int>(len), &textSize) ||
        !ExtTextOutW(hdc, 0, 0, ETO_OPAQUE, nullptr, utf16, len, nullptr)) {
        return false;
    }

    outRgba.assign(static_cast<size_t>(4 * textSize.cx * textSize.cy), 0);
    outGlyph.width = static_cast<unsigned int>(textSize.cx);
    outGlyph.height = static_cast<unsigned int>(textSize.cy);
    outGlyph.offsetX = 0;
    const int heightDiff = static_cast<int>(textSize.cy) - m_baselineHeight;
    outGlyph.offsetY = heightDiff / 2 - heightDiff;
    outGlyph.advanceX = static_cast<int>(textSize.cx);
    outGlyph.advanceY = 0;

    ColorImageView dstView(outRgba.data(), textSize.cx, textSize.cy);
    for (unsigned int x = 0; x < m_dibSize; ++x) {
        for (unsigned int y = 0; y < m_dibSize; ++y) {
            const unsigned int rgb = m_dibBits[x + y * m_dibSize];
            Color* dst = dstView.GetPixel(static_cast<int>(x), static_cast<int>(y), true);
            if (dst) {
                const uint8_t r = static_cast<uint8_t>(rgb & 0xFFu);
                const uint8_t g = static_cast<uint8_t>((rgb >> 8) & 0xFFu);
                const uint8_t b = static_cast<uint8_t>((rgb >> 16) & 0xFFu);
                dst->r = 255;
                dst->g = 255;
                dst->b = 255;
                dst->a = static_cast<uint8_t>(static_cast<float>(r + g + b) / 3.0f);
            }
        }
    }

    return true;
}

std::unique_ptr<FontRenderer> CreateFontRenderer(const char* faceName, const FontStyle& style) {
    auto renderer = std::make_unique<GdiFontRenderer>();
    renderer->Init(faceName, style);
    return renderer;
}

} // namespace aw::gfx
