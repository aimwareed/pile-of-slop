#pragma once

#include "resource.hpp"
#include "texture.hpp"

#include <memory>
#include <vector>

namespace aw::gfx {

struct FontStyle {
    int height = 0;
    int weight = 400;
    bool italic = false;
    bool antiAliased = false;
    bool shadow = false;
    bool outlined = false;
};

struct FontGlyph {
    ResourceRef<Texture> texture;
    float u0 = 0.0f;
    float v0 = 0.0f;
    float u1 = 0.0f;
    float v1 = 0.0f;
    unsigned int width = 0;
    unsigned int height = 0;
    int offsetX = 0;
    int offsetY = 0;
    int advanceX = 0;
    int advanceY = 0;
    int outlinePad = 0;
    bool valid = false;
    bool failed = false;
};
static_assert(sizeof(FontGlyph) == 52, "FontGlyph size mismatch");

class FontRenderer {
public:
    virtual ~FontRenderer() = default;
    virtual bool IsValidGlyph(unsigned int codepoint) = 0;
    virtual bool GetGlyphData(unsigned int codepoint, std::vector<unsigned char>& outRgba, FontGlyph& outGlyph) = 0;

    int GetBaselineHeight() const { return m_baselineHeight; }

protected:
    int m_baselineHeight = 0;
};

class GdiFontRenderer : public FontRenderer {
public:
    ~GdiFontRenderer() override;

    void Init(const char* faceName, const FontStyle& style);
    bool IsValidGlyph(unsigned int codepoint) override;
    bool GetGlyphData(unsigned int codepoint, std::vector<unsigned char>& outRgba, FontGlyph& outGlyph) override;

private:
    void* m_font = nullptr;
    void* m_dc = nullptr;
    void* m_bitmap = nullptr;
    unsigned int* m_dibBits = nullptr;
    unsigned int m_dibSize = 0;
    void* m_glyphSet = nullptr;
};

std::unique_ptr<FontRenderer> CreateFontRenderer(const char* faceName, const FontStyle& style);

} // namespace aw::gfx
