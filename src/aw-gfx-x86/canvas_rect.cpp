#include "canvas_rect.hpp"
#include "renderlist.hpp"
#include "vertexutils.hpp"
#include "../aw-ui-x86/coord.hpp"

namespace aw::gfx {

CanvasRect::CanvasRect(RenderList* list, Texture* texture)
    : CanvasBase(list), m_texture(texture), m_prevTexture(list->GetBoundTexture()) {
    m_gradientColors.fill({0, 0, 0, 0});
    list->BindTexture(texture);
}

CanvasRect::~CanvasRect() {
    m_list->BindTexture(m_prevTexture);
}

void CanvasRect::DrawFilled(const aw::ui::Rect& rect) {
    DrawFilled(
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(ui::detail::addPixels(rect.x, rect.w)),
        static_cast<float>(ui::detail::addPixels(rect.y, rect.h)));
}

void CanvasRect::DrawFilled(float x0, float y0, float x1, float y1) {
    m_list->BindTexture(m_texture);
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, 6u, sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);

    const Vector2 p0(x0, y0);
    const Vector2 p1(x1, y1);
    const Vector2 uv0(0.0f, 0.0f);
    const Vector2 uv1(m_uScale, m_vScale);

    if (m_rotation == 0.0f) {
        VertexUtils::GenerateRect(verts, p0, p1, m_color, uv0, uv1);
    } else {
        VertexUtils::GenerateRectRotated(verts, p0, p1, m_rotation, m_color, uv0, uv1);
    }

    if (m_hasGradient) {
        verts[0].color = m_gradientColors[0];
        verts[1].color = m_gradientColors[1];
        verts[2].color = m_gradientColors[2];
        verts[3].color = m_gradientColors[0];
        verts[4].color = m_gradientColors[2];
        verts[5].color = m_gradientColors[3];
    }

    PostProcessVertex(verts, 6u);
}

void CanvasRect::DrawOutline(const aw::ui::Rect& rect, float thickness) {
    DrawOutline(
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(ui::detail::addPixels(rect.x, rect.w)),
        static_cast<float>(ui::detail::addPixels(rect.y, rect.h)),
        thickness);
}

void CanvasRect::DrawOutline(float x0, float y0, float x1, float y1, float thickness) {
    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, 24u, sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);

    const Vector2 uv0(0.0f, 0.0f);
    const Vector2 uv1(1.0f, 1.0f);

    VertexUtils::GenerateRect(verts + 0,  {x0, y0},             {x1, y0 + thickness}, m_color, uv0, uv1);
    VertexUtils::GenerateRect(verts + 6,  {x0, y1 - thickness}, {x1, y1},             m_color, uv0, uv1);
    VertexUtils::GenerateRect(verts + 12, {x0, y0 + thickness}, {x0 + thickness, y1 - thickness}, m_color, uv0, uv1);
    VertexUtils::GenerateRect(verts + 18, {x1 - thickness, y0 + thickness}, {x1, y1 - thickness}, m_color, uv0, uv1);

    PostProcessVertex(verts, 24u);
}

void CanvasRect::SetGradient(Color tl, Color tr, Color br, Color bl) {
    m_hasGradient = true;
    m_list->ColorModulate(tl);
    m_list->ColorModulate(tr);
    m_list->ColorModulate(br);
    m_list->ColorModulate(bl);
    m_gradientColors = {tl, tr, br, bl};
}

} // namespace aw::gfx
