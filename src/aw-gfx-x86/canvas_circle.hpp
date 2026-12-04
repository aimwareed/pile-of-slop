#pragma once

#include "canvas_base.hpp"

namespace aw {
class Vector3;
}

namespace aw::gfx {

class CanvasCircle : public CanvasBase {
public:
    explicit CanvasCircle(RenderList* list);

    void Draw3D(const aw::Vector3& origin, const aw::Vector3& normal, float radius, bool filled, float quality);
    void Draw(float cx, float cy, float radius, bool filled, float quality);
    void DrawFade3D(
        const aw::Vector3& origin,
        const aw::Vector3& normal,
        float radius,
        Color innerColor,
        Color outerColor,
        float quality);
    void DrawFade(float cx, float cy, float radius, Color innerColor, Color outerColor, float quality);
};

} // namespace aw::gfx
