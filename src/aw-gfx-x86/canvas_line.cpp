#include "canvas_line.hpp"
#include "renderlist.hpp"
#include "vertexutils.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::gfx {

CanvasLine::CanvasLine(RenderList* list) : CanvasBase(list) {}

void CanvasLine::Draw3D(const aw::Vector3& start, const aw::Vector3& end) {
    Draw3D(start, end, m_color, m_color);
}

void CanvasLine::Draw3D(const aw::Vector3& start, const aw::Vector3& end, Color c0, Color c1) {
    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Lines, kVertex3DFormat, rawVerts, 2u, sizeof(Vertex3D));
    auto* verts = static_cast<Vertex3D*>(rawVerts);
    verts[0] = {start.x, start.y, start.z, 0.0f, 0.0f, c0};
    verts[1] = {end.x, end.y, end.z, 0.0f, 0.0f, c1};
}

void CanvasLine::Draw(float x0, float y0, float x1, float y1) {
    m_list->BindTexture(nullptr);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Lines, kVertex2DFormat, rawVerts, 2u, sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);
    VertexUtils::GenerateLine(verts, {x0, y0}, {x1, y1}, m_color);
    PostProcessVertex(verts, 2u);
}

} // namespace aw::gfx
