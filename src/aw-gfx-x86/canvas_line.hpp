#pragma once

#include "canvas_base.hpp"

namespace aw {
class Vector3;
}

namespace aw::gfx {

class CanvasLine : public CanvasBase {
public:
    explicit CanvasLine(RenderList* list);

    void Draw3D(const aw::Vector3& start, const aw::Vector3& end);
    void Draw3D(const aw::Vector3& start, const aw::Vector3& end, Color c0, Color c1);
    void Draw(float x0, float y0, float x1, float y1);
};

} // namespace aw::gfx
