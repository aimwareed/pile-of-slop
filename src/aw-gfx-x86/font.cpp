#include "font.hpp"
#include "renderresources.hpp"

#include <algorithm>
#include <cstring>
#include <utility>
#include <fmt/format.h>

namespace aw::gfx {

Font::Font(const char* faceName, const FontStyle& style)
    : m_faceName(faceName ? faceName : ""), m_style(style) {
    m_renderer = CreateFontRenderer(m_faceName.c_str(), m_style);

    if (m_faceName == "Titillium Web") {
        FontStyle fallbackStyle = m_style;
        fallbackStyle.height = static_cast<int>(static_cast<float>(fallbackStyle.height) * 0.8f);
        fallbackStyle.weight -= 100;
        m_fallbackRenderer = CreateFontRenderer("Arial", fallbackStyle);
    } else {
        m_fallbackRenderer = CreateFontRenderer("Arial", m_style);
    }

    m_height = m_renderer->GetBaselineHeight();
    m_cellSize = static_cast<unsigned int>(2 * style.height);
    m_glyphBoxSize = (m_cellSize / 6u) * 4u;
    m_cellsPerRow = 512u / m_cellSize;
    m_cellsPerAtlas = m_cellsPerRow * m_cellsPerRow;
}

FontGlyph* Font::GetGlyph(unsigned int codepoint) {
    if (codepoint < 256u) {
        FontGlyph& glyph = m_asciiGlyphs[codepoint];
        if (glyph.valid) {
            return &glyph;
        }
        if (glyph.failed) {
            return nullptr;
        }
        if (CreateGlyph(codepoint, glyph)) {
            glyph.valid = true;
            return &glyph;
        }
        glyph.failed = true;
        return nullptr;
    }

    if (auto it = m_unicodeGlyphs.find(codepoint); it != m_unicodeGlyphs.end()) {
        return &it->second;
    }
    if (m_invalidGlyphs.contains(codepoint)) {
        return nullptr;
    }

    std::pair<unsigned int, FontGlyph> entry{codepoint, {}};
    if (CreateGlyph(codepoint, entry.second)) {
        return &m_unicodeGlyphs.emplace(std::move(entry)).first->second;
    }

    m_invalidGlyphs.insert(codepoint);
    return nullptr;
}

bool Font::CreateGlyph(unsigned int codepoint, FontGlyph& outGlyph) {
    std::vector<unsigned char> glyphRgba;
    const bool ok = (m_renderer->IsValidGlyph(codepoint) && m_renderer->GetGlyphData(codepoint, glyphRgba, outGlyph)) ||
        m_fallbackRenderer->GetGlyphData(codepoint, glyphRgba, outGlyph);
    if (!ok) {
        return false;
    }

    if (m_curAtlasSlot < m_cellsPerAtlas && !m_atlasTextures.empty()) {
        outGlyph.texture = m_atlasTextures.back();
    } else {
        const unsigned int mips = m_style.shadow ? 3u : 1u;
        outGlyph.texture = GetResources()->CreateTexture(512u, 512u, mips);
        outGlyph.texture->SetName(fmt::format("{}.{}", GetName(), m_atlasTextures.size()));
        m_curAtlasSlot = 0;
        m_atlasTextures.push_back(outGlyph.texture);
    }

    const unsigned int slot = m_curAtlasSlot++;
    const unsigned int row = slot / m_cellsPerRow;
    const unsigned int col = slot % m_cellsPerRow;
    const unsigned int px = col * m_cellSize;
    const unsigned int py = row * m_cellSize;
    const unsigned int pad = (m_cellSize - m_glyphBoxSize) >> 1;

    unsigned char* atlasPixels = outGlyph.texture->Lock();
    if (!m_style.outlined) {
        const auto* srcPixels = reinterpret_cast<const unsigned int*>(glyphRgba.data());
        for (unsigned int x = 0; x < outGlyph.width; ++x) {
            for (unsigned int y = 0; y < outGlyph.height; ++y) {
                const unsigned int dstOffset = ((py + pad + y) * 512u + (px + pad + x)) * 4u;
                *reinterpret_cast<unsigned int*>(atlasPixels + dstOffset) = srcPixels[x + y * outGlyph.width];
            }
        }
    } else {
        RenderGlyphOutline(atlasPixels, px + pad, py + pad, glyphRgba.data(), outGlyph);
    }
    outGlyph.texture->Unlock();

    const unsigned int outlinePad = m_style.outlined ? 1u : 0u;
    outGlyph.outlinePad = static_cast<int>(outlinePad);

    constexpr float kInvAtlasSize = 1.0f / 512.0f;
    outGlyph.u0 = static_cast<float>(px + pad - outlinePad) * kInvAtlasSize;
    outGlyph.v0 = static_cast<float>(py + pad - outlinePad) * kInvAtlasSize;
    outGlyph.u1 = static_cast<float>(px + pad + m_glyphBoxSize) * kInvAtlasSize;
    outGlyph.v1 = static_cast<float>(py + pad + m_glyphBoxSize) * kInvAtlasSize;

    return true;
}

void Font::RenderGlyphOutline(
    unsigned char* atlasPixels,
    unsigned int dstX,
    unsigned int dstY,
    unsigned char* glyphRgba,
    FontGlyph& glyph) {
    for (unsigned int x = 0; x < glyph.width; ++x) {
        for (unsigned int y = 0; y < glyph.height; ++y) {
            const uint8_t srcAlpha = glyphRgba[4u * (x + y * glyph.width) + 3u];
            for (int dx = -1; dx <= 1; ++dx) {
                for (int dy = -1; dy <= 1; ++dy) {
                    const int tx = static_cast<int>(dstX + x) + dx;
                    const int ty = static_cast<int>(dstY + y) + dy;
                    unsigned char* px = &atlasPixels[(ty * 512 + tx) * 4];
                    px[0] = 0;
                    px[1] = 0;
                    px[2] = 0;

                    if (m_style.antiAliased) {
                        const uint8_t addAlpha = srcAlpha
                            ? static_cast<uint8_t>(static_cast<float>(srcAlpha) * (80.0f / 255.0f))
                            : 0u;
                        px[3] = static_cast<uint8_t>(std::min<int>(255, static_cast<int>(px[3]) + addAlpha));
                    } else {
                        unsigned int outlineAlpha = 0u;
                        if (srcAlpha != 0u) {
                            outlineAlpha = (dx == 0 || dy == 0) ? 150u : 80u;
                        }
                        if (px[3] < outlineAlpha) {
                            px[3] = static_cast<uint8_t>(outlineAlpha);
                        }
                    }
                }
            }
        }
    }

    for (unsigned int x = 0; x < glyph.width; ++x) {
        for (unsigned int y = 0; y < glyph.height; ++y) {
            const unsigned int srcIdx = 4u * (x + y * glyph.width);
            const uint8_t srcAlpha = glyphRgba[srcIdx + 3u];
            if (srcAlpha != 0u) {
                unsigned char* px = &atlasPixels[((dstY + y) * 512u + (dstX + x)) * 4u];
                px[0] = glyphRgba[srcIdx];
                px[1] = glyphRgba[srcIdx + 1u];
                px[2] = glyphRgba[srcIdx + 2u];
                px[3] = static_cast<uint8_t>(std::min<int>(255, static_cast<int>(px[3]) + srcAlpha));
            }
        }
    }
}

} // namespace aw::gfx
