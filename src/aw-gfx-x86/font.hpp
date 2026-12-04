#pragma once

#include "gdifontrenderer.hpp"
#include "resource.hpp"
#include "texture.hpp"

#include <array>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace aw::gfx {

class Font : public Resource<Font> {
public:
    static constexpr unsigned int kType = 1340009438u;

    Font(const char* faceName, const FontStyle& style);
    ~Font() override = default;

    FontGlyph* GetGlyph(unsigned int codepoint);

    int GetHeight() const { return m_height; }
    unsigned int GetGlyphBoxSize() const { return m_glyphBoxSize; }

protected:
    bool CreateGlyph(unsigned int codepoint, FontGlyph& outGlyph);
    void RenderGlyphOutline(
        unsigned char* atlasPixels,
        unsigned int dstX,
        unsigned int dstY,
        unsigned char* glyphRgba,
        FontGlyph& glyph);

private:
    std::string m_faceName;
    FontStyle m_style{};
    std::array<FontGlyph, 256> m_asciiGlyphs{};
    std::unordered_map<unsigned int, FontGlyph> m_unicodeGlyphs;
    std::unordered_set<unsigned int> m_invalidGlyphs;
    std::unique_ptr<FontRenderer> m_renderer;
    std::unique_ptr<FontRenderer> m_fallbackRenderer;
    int m_height = 0;
    unsigned int m_glyphBoxSize = 0;
    unsigned int m_cellSize = 0;
    unsigned int m_cellsPerAtlas = 0;
    unsigned int m_cellsPerRow = 0;
    std::vector<ResourceRef<Texture>> m_atlasTextures;
    unsigned int m_curAtlasSlot = 0;
};

} // namespace aw::gfx
