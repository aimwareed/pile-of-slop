#pragma once

#include "canvas_base.hpp"

namespace aw::ui {
class Rect;
}

namespace aw::gfx {

class CanvasRoundRect : public CanvasBase {
public:
    explicit CanvasRoundRect(RenderList* list);
    ~CanvasRoundRect();

    void Draw(const aw::ui::Rect& rect, bool filled);
    void Draw(float x0, float y0, float x1, float y1, bool filled);
    void SetRoundCorners(bool tl, bool tr, bool bl, bool br);
    void SetRoundFactor(float radius);

private:
    float m_roundFactor = 8.0f;
    bool m_roundTL = true;
    bool m_roundTR = true;
    bool m_roundBL = true;
    bool m_roundBR = true;
};

} // namespace aw::gfx
