#include "canvas_base.hpp"
#include "renderlist.hpp"
#include "../aw-core-x86/vector2.hpp"

namespace aw::gfx {

CanvasBase::CanvasBase(RenderList* list)
    : m_list(list), m_color{255, 255, 255, 255} {
    m_list->ColorModulate(m_color);
}

void CanvasBase::PostProcessVertex(Vertex2D* vertices, unsigned int count) {
    if (!m_list->HasIdentityTransform2D()) {
        const Matrix2x3& mat = m_list->GetTransform2D();
        for (unsigned int i = 0; i < count; ++i) {
            const Vector2 transformed = Vector2(vertices[i].x, vertices[i].y).Transform(mat);
            vertices[i].x = transformed.x;
            vertices[i].y = transformed.y;
        }
    }
}

void CanvasBase::SetColor(Color color) {
    m_color = color;
    m_list->ColorModulate(m_color);
}

} // namespace aw::gfx
