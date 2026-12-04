#pragma once

#include "canvas_base.hpp"

namespace aw::gfx {

class CanvasTriangle : public CanvasBase {
public:
    explicit CanvasTriangle(RenderList* list);

    void Draw(float x0, float y0, float x1, float y1, float x2, float y2, bool filled);
};

} // namespace aw::gfx
