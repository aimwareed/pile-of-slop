#include "canvas_text.hpp"
#include "font.hpp"
#include "renderlist.hpp"
#include "vertexutils.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-ui-x86/coord.hpp"

#include <climits>
#include <cmath>

namespace aw::gfx {

CanvasText::CanvasText(RenderList* list, Font* font)
    : CanvasBase(list), m_font(font), m_defaultFont(font) {
    const Scissor& scissor = list->GetScissor();
    m_clipLeft = static_cast<float>(scissor.x);
    m_clipTop = static_cast<float>(scissor.y);
    m_clipRight = static_cast<float>(scissor.x + scissor.w);
    m_clipBottom = static_cast<float>(scissor.y + scissor.h);
}

float CanvasText::CalcAlign(CanvasTextAlign align, float size) {
    if (align == CanvasTextAlign::Bottom || align == CanvasTextAlign::Right) {
        return std::floor(size);
    }
    if (align == CanvasTextAlign::Center) {
        return std::floor((size + 1.0f) * 0.5f);
    }
    return 0.0f;
}

void CanvasText::Draw3D(const aw::Vector3& origin, const aw::EulerAngles& angles, float scale) {
    Vector3 right{};
    Vector3 up{};
    angles.Vectors(nullptr, &right, &up);
    right.x *= -1.0f;
    right.y *= -1.0f;
    right.z *= -1.0f;
    up.x *= -1.0f;
    up.y *= -1.0f;
    up.z *= -1.0f;

    const float totalW = static_cast<float>(GetWidth(INT_MAX)) * scale;
    const float totalH = static_cast<float>(m_defaultFont->GetHeight()) * scale;
    float penX = totalW * -0.5f;
    float penY = totalH * -0.5f;

    m_savedColor = m_color;
    const char* p = m_text;

    while (*p != '\0') {
        const char* prev;
        do {
            prev = p;
            p = ProcessRichText(p, m_font, m_color);
        } while (prev != p);

        if (*p == '\0') {
            break;
        }

        char32_t cp = 0;
        p += aw::UTF8ToUTF32(p, &cp);
        FontGlyph* glyph = m_font->GetGlyph(cp);
        if (!glyph) {
            continue;
        }

        const float pad = static_cast<float>(glyph->outlinePad) * scale;
        const float boxSize = static_cast<float>(m_font->GetGlyphBoxSize());
        const float gx0 = (static_cast<float>(glyph->offsetX) * scale + penX) - pad;
        const float gy0 = (static_cast<float>(glyph->offsetY) * scale + penY) - pad;
        const float gx1 = (static_cast<float>(glyph->offsetX) + boxSize) * scale + penX;
        const float gy1 = (static_cast<float>(glyph->offsetY) + boxSize) * scale + penY;

        m_list->BindTexture(glyph->texture.Get());
        void* rawVerts = nullptr;
        m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex3DFormat, rawVerts, 6u, sizeof(Vertex3D));
        auto* verts = static_cast<Vertex3D*>(rawVerts);

        const auto makeV3 = [&](float lx, float ly, float u, float v) -> Vertex3D {
            return {
                origin.x + right.x * lx + up.x * ly,
                origin.y + right.y * lx + up.y * ly,
                origin.z + right.z * lx + up.z * ly,
                u,
                v,
                m_color
            };
        };

        verts[0] = makeV3(gx0, gy0, glyph->u0, glyph->v0);
        verts[1] = makeV3(gx1, gy0, glyph->u1, glyph->v0);
        verts[2] = makeV3(gx1, gy1, glyph->u1, glyph->v1);
        verts[3] = makeV3(gx0, gy0, glyph->u0, glyph->v0);
        verts[4] = makeV3(gx1, gy1, glyph->u1, glyph->v1);
        verts[5] = makeV3(gx0, gy1, glyph->u0, glyph->v1);

        penX += static_cast<float>(glyph->advanceX) * scale;
        penY += static_cast<float>(glyph->advanceY) * scale;
    }
}

void CanvasText::Draw(const aw::ui::Coord& pos) {
    Draw(static_cast<float>(pos.x), static_cast<float>(pos.y), INT_MAX);
}

void CanvasText::Draw(const aw::ui::Rect& rect, CanvasTextAlign align) {
    const float w = static_cast<float>(GetWidth(INT_MAX));
    const float h = static_cast<float>(m_font->GetHeight());
    const float vPad = static_cast<float>(rect.h) - h;
    float drawX = static_cast<float>(rect.x);
    const float drawY = (static_cast<float>(rect.y) + static_cast<float>(rect.h) * 0.5f) - h * 0.5f;

    switch (align) {
    case CanvasTextAlign::Left:
        drawX += vPad * 0.5f;
        break;
    case CanvasTextAlign::Right:
        drawX += static_cast<float>(rect.w) - (vPad + w);
        break;
    case CanvasTextAlign::Center:
        drawX += static_cast<float>(rect.w) * 0.5f - w * 0.5f;
        break;
    default:
        break;
    }

    Draw(std::floor(drawX), std::floor(drawY), INT_MAX);
}

bool CanvasText::Draw(float x, float y, int maxChars) {
    m_savedColor = m_color;
    const char* start = m_text + m_offset;
    const char* p = start;
    float curX = x;
    float curY = y;

    if (*p != '\0') {
        while (maxChars-- > 0) {
            const char* prev;
            do {
                prev = p;
                p = ProcessRichText(p, m_font, m_color);
            } while (prev != p);

            if (*p == '\0') {
                break;
            }

            char32_t cp = 0;
            p += aw::UTF8ToUTF32(p, &cp);
            FontGlyph* glyph = m_font->GetGlyph(cp);
            if (!glyph) {
                continue;
            }

            const float pad = static_cast<float>(glyph->outlinePad);
            const float boxSize = static_cast<float>(m_font->GetGlyphBoxSize());
            Vector2 p0(static_cast<float>(glyph->offsetX) + curX - pad, static_cast<float>(glyph->offsetY) + curY - pad);
            Vector2 p1(static_cast<float>(glyph->offsetX) + curX + boxSize, static_cast<float>(glyph->offsetY) + curY + boxSize);

            if (!m_list->HasIdentityTransform2D()) {
                const Matrix2x3& mat = m_list->GetTransform2D();
                p0 = p0.Transform(mat);
                p1 = p1.Transform(mat);
            }

            const bool clipped =
                p0.x > m_clipRight ||
                p0.y > m_clipBottom ||
                m_clipLeft > p1.x ||
                m_clipTop > p1.y;
            if (!clipped) {
                m_list->BindTexture(glyph->texture.Get());
                void* rawVerts = nullptr;
                m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, 6u, sizeof(Vertex2D));
                VertexUtils::GenerateRect(
                    static_cast<Vertex2D*>(rawVerts),
                    p0,
                    p1,
                    m_color,
                    {glyph->u0, glyph->v0},
                    {glyph->u1, glyph->v1});
            }

            curX += static_cast<float>(glyph->advanceX);
            curY += static_cast<float>(glyph->advanceY);
        }
    }

    if (maxChars != INT_MAX) {
        m_offset += static_cast<int>(p - start);
    }
    m_cursorX = curX;
    m_cursorY = curY;
    return p != start;
}

void CanvasText::DrawAlign(const aw::ui::Coord& pos, CanvasTextAlign hAlign, CanvasTextAlign vAlign) {
    DrawAlign(static_cast<float>(pos.x), static_cast<float>(pos.y), hAlign, vAlign);
}

void CanvasText::DrawAlign(float x, float y, CanvasTextAlign hAlign, CanvasTextAlign vAlign) {
    const float w = static_cast<float>(GetWidth(INT_MAX));
    const float h = static_cast<float>(m_font->GetHeight());
    Draw(x - CalcAlign(hAlign, w), y - CalcAlign(vAlign, h), INT_MAX);
}

int CanvasText::GetHeight() {
    return m_font->GetHeight();
}

int CanvasText::GetWidth(int maxChars) {
    int totalWidth = 0;
    const char* p = m_text;
    Font* curFont = m_font;
    Color curColor = m_color;

    while (*p != '\0' && maxChars-- > 0) {
        const char* prev;
        do {
            prev = p;
            p = ProcessRichText(p, curFont, curColor);
        } while (prev != p);

        if (*p == '\0') {
            break;
        }

        char32_t cp = 0;
        p += aw::UTF8ToUTF32(p, &cp);
        if (FontGlyph* glyph = curFont->GetGlyph(cp)) {
            totalWidth += glyph->advanceX;
        }
    }
    return totalWidth;
}

const char* CanvasText::ProcessRichText(const char* ptr, Font*& curFont, Color& curColor) {
    if (!m_richText || static_cast<unsigned char>(ptr[0]) != 0xFFu) {
        return ptr;
    }

    switch (static_cast<unsigned char>(ptr[1])) {
    case 1:
        switch (static_cast<unsigned char>(ptr[2])) {
        case 1:
            curFont = m_defaultFont;
            return ptr + 3;
        case 2:
            if (m_richFont2) {
                curFont = m_richFont2;
                return ptr + 3;
            }
            return ptr + 3;
        case 3:
            if (m_richFont3) {
                curFont = m_richFont3;
                return ptr + 3;
            }
            return ptr + 3;
        default:
            return ptr + 3;
        }
    case 2: {
        curColor.r = static_cast<uint8_t>(ptr[2]);
        curColor.g = static_cast<uint8_t>(ptr[3]);
        curColor.b = static_cast<uint8_t>(ptr[4]);
        const uint8_t alpha = static_cast<uint8_t>(ptr[5]);
        curColor.a = static_cast<uint8_t>(
            (static_cast<float>(m_savedColor.a) / 255.0f) * static_cast<float>(alpha));
        m_list->ColorModulate(curColor);
        return ptr + 6;
    }
    case 3:
        curColor = m_savedColor;
        return ptr + 2;
    default:
        return ptr + 1;
    }
}

void CanvasText::SetText(const char* text) {
    m_text = text ? text : "";
    m_offset = 0;
}

} // namespace aw::gfx
