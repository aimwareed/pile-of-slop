#pragma once

#include "canvas_base.hpp"

namespace aw::ui {
class Rect;
}

namespace aw::gfx {

class CanvasBoxShadow : public CanvasBase {
public:
    explicit CanvasBoxShadow(RenderList* list);
    ~CanvasBoxShadow() = default;

    void DrawOutline(const aw::ui::Rect& rect);
    void DrawOutline(float x0, float y0, float x1, float y1);
    void SetRadius(float radius);

private:
    float m_radius = 8.0f;
};

} // namespace aw::gfx
