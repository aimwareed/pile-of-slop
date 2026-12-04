#include "canvas_triangle.hpp"
#include "renderlist.hpp"

namespace aw::gfx {

CanvasTriangle::CanvasTriangle(RenderList* list) : CanvasBase(list) {}

void CanvasTriangle::Draw(float x0, float y0, float x1, float y1, float x2, float y2, bool filled) {
    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;

    if (filled) {
        m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, 3u, sizeof(Vertex2D));
        auto* verts = static_cast<Vertex2D*>(rawVerts);
        verts[0] = {x0, y0, 0.0f, 0.0f, m_color};
        verts[1] = {x1, y1, 0.0f, 0.0f, m_color};
        verts[2] = {x2, y2, 0.0f, 0.0f, m_color};
        PostProcessVertex(verts, 3u);
    } else {
        m_list->DrawDynamicVertexPtr(PrimitiveType::Lines, kVertex2DFormat, rawVerts, 6u, sizeof(Vertex2D));
        auto* verts = static_cast<Vertex2D*>(rawVerts);
        verts[0] = {x0, y0, 0.0f, 0.0f, m_color};
        verts[1] = {x1, y1, 0.0f, 0.0f, m_color};
        verts[2] = {x1, y1, 0.0f, 0.0f, m_color};
        verts[3] = {x2, y2, 0.0f, 0.0f, m_color};
        verts[4] = {x2, y2, 0.0f, 0.0f, m_color};
        verts[5] = {x0, y0, 0.0f, 0.0f, m_color};
        PostProcessVertex(verts, 6u);
    }
}

} // namespace aw::gfx
