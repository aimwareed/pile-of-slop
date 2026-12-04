#pragma once
namespace aw::lua::ui { class LuaEditor; }

#include "canvas_base.hpp"

namespace aw {
class EulerAngles;
class Vector3;
}

namespace aw::ui {
namespace component { class TextEdit; }
class Coord;
class Rect;
}

namespace aw::gfx {

class Font;

class CanvasText : public CanvasBase {
public:
    CanvasText(RenderList* list, Font* font);

    static float CalcAlign(CanvasTextAlign align, float size);

    void Draw3D(const aw::Vector3& origin, const aw::EulerAngles& angles, float scale);
    void Draw(const aw::ui::Coord& pos);
    void Draw(const aw::ui::Rect& rect, CanvasTextAlign align);
    bool Draw(float x, float y, int maxChars);
    void DrawAlign(const aw::ui::Coord& pos, CanvasTextAlign hAlign, CanvasTextAlign vAlign);
    void DrawAlign(float x, float y, CanvasTextAlign hAlign, CanvasTextAlign vAlign);

    int GetHeight();
    int GetWidth(int maxChars);
    const char* ProcessRichText(const char* ptr, Font*& curFont, Color& curColor);
    void SetText(const char* text);

    void SetFont(Font* font) { m_font = font; }
    void SetRichTextEnabled(bool enabled) { m_richText = enabled; }
    void SetRichFonts(Font* font2, Font* font3) {
        m_richFont2 = font2;
        m_richFont3 = font3;
    }

private:
    friend class aw::ui::component::TextEdit;
    friend class aw::lua::ui::LuaEditor;
    Font* m_font = nullptr;
    Font* m_defaultFont = nullptr;
    const char* m_text = "";
    int m_offset = 0;
    float m_cursorX = 0.0f;
    float m_cursorY = 0.0f;
    bool m_richText = false;
    Font* m_richFont2 = nullptr;
    Font* m_richFont3 = nullptr;
    Color m_savedColor{};
    float m_clipLeft = 0.0f;
    float m_clipTop = 0.0f;
    float m_clipRight = 0.0f;
    float m_clipBottom = 0.0f;
};

} // namespace aw::gfx
