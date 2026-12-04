#pragma once

#include "color.hpp"
#include "common.hpp"

namespace aw::gfx {

class RenderList;

class CanvasBase {
public:
    explicit CanvasBase(RenderList* list);

    void PostProcessVertex(Vertex2D* vertices, unsigned int count);
    void SetColor(Color color);

protected:
    RenderList* m_list = nullptr;
    Color m_color{255, 255, 255, 255};
};

} // namespace aw::gfx
