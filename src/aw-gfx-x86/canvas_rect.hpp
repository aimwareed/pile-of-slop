#pragma once

#include "canvas_base.hpp"

#include <array>

namespace aw::ui {
class Rect;
}

namespace aw::gfx {

class Texture;

class CanvasRect : public CanvasBase {
public:
    CanvasRect(RenderList* list, Texture* texture);
    ~CanvasRect();

    void DrawFilled(const aw::ui::Rect& rect);
    void DrawFilled(float x0, float y0, float x1, float y1);
    void DrawOutline(const aw::ui::Rect& rect, float thickness);
    void DrawOutline(float x0, float y0, float x1, float y1, float thickness);
    void SetRotation(float angle) { m_rotation = angle; }
    void SetUVScale(float u, float v) { m_uScale = u; m_vScale = v; }
    void SetGradient(Color tl, Color tr, Color br, Color bl);

private:
    Texture* m_texture = nullptr;
    Texture* m_prevTexture = nullptr;
    float m_uScale = 1.0f;
    float m_vScale = 1.0f;
    float m_rotation = 0.0f;
    bool m_hasGradient = false;
    std::array<Color, 4> m_gradientColors{};
};

} // namespace aw::gfx
