#include "canvas_boxshadow.hpp"
#include "canvas_resources.hpp"
#include "renderlist.hpp"
#include "vertexutils.hpp"
#include "../aw-ui-x86/coord.hpp"

namespace aw::gfx {

constexpr SubTexture BoxShadowTopLeft{0.0f, 0.0f, 0.25f, 0.25f};
constexpr SubTexture BoxShadowSideLeft{0.0f, 0.25f, 0.25f, 0.75f};
constexpr SubTexture BoxShadowBottomLeft{0.0f, 0.75f, 0.25f, 1.0f};
constexpr SubTexture BoxShadowTopRight{0.75f, 0.0f, 1.0f, 0.25f};
constexpr SubTexture BoxShadowSideRight{0.75f, 0.25f, 1.0f, 0.75f};
constexpr SubTexture BoxShadowBottomRight{0.75f, 0.75f, 1.0f, 1.0f};
constexpr SubTexture BoxShadowTopSide{0.25f, 0.0f, 0.75f, 0.25f};
constexpr SubTexture BoxShadowCenter{0.25f, 0.25f, 0.75f, 0.75f};
constexpr SubTexture BoxShadowBottomSide{0.25f, 0.75f, 0.75f, 1.0f};

CanvasBoxShadow::CanvasBoxShadow(RenderList* list) : CanvasBase(list) {
    SetColor(Color{0, 0, 0, 255});
}

void CanvasBoxShadow::DrawOutline(const aw::ui::Rect& rect) {
    DrawOutline(
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(rect.x + rect.w),
        static_cast<float>(rect.y + rect.h));
}

void CanvasBoxShadow::DrawOutline(float x0, float y0, float x1, float y1) {
    CanvasResources* res = m_list->GetCanvasResources();
    m_list->BindTexture(res->boxShadowOutline.Get());

    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, 54u, sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);
    auto* cur = verts;

    const float r = m_radius;
    const auto emitPatch = [&](float px0, float py0, float px1, float py1, const SubTexture& st) {
        VertexUtils::GenerateRect(cur, {px0, py0}, {px1, py1}, m_color, {st.u0, st.v0}, {st.u1, st.v1});
        cur += 6;
    };

    emitPatch(x0 - r, y0 - r, x0, y0, BoxShadowTopLeft);
    emitPatch(x1, y0 - r, x1 + r, y0, BoxShadowTopRight);
    emitPatch(x0, y0 - r, x1, y0, BoxShadowTopSide);

    emitPatch(x0 - r, y0, x0, y1, BoxShadowSideLeft);
    emitPatch(x1, y0, x1 + r, y1, BoxShadowSideRight);
    emitPatch(x0, y0, x1, y1, BoxShadowCenter);

    emitPatch(x0 - r, y1, x0, y1 + r, BoxShadowBottomLeft);
    emitPatch(x1, y1, x1 + r, y1 + r, BoxShadowBottomRight);
    emitPatch(x0, y1, x1, y1 + r, BoxShadowBottomSide);

    PostProcessVertex(verts, 54u);
}

void CanvasBoxShadow::SetRadius(float radius) {
    m_radius = radius;
}

} // namespace aw::gfx
