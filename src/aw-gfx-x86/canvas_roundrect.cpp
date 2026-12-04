#include "canvas_roundrect.hpp"
#include "canvas_resources.hpp"
#include "renderlist.hpp"
#include "vertexutils.hpp"
#include "../aw-ui-x86/coord.hpp"

namespace aw::gfx {

extern const SubTexture BoxRoundTopLeft{0.0f, 0.0f, 0.25f, 0.25f};
extern const SubTexture BoxRoundSideLeft{0.0f, 0.25f, 0.25f, 0.75f};
extern const SubTexture BoxRoundBottomLeft{0.0f, 0.75f, 0.25f, 1.0f};
extern const SubTexture BoxRoundTopRight{0.75f, 0.0f, 1.0f, 0.25f};
extern const SubTexture BoxRoundSideRight{0.75f, 0.25f, 1.0f, 0.75f};
extern const SubTexture BoxRoundBottomRight{0.75f, 0.75f, 1.0f, 1.0f};
extern const SubTexture BoxRoundTopSide{0.25f, 0.0f, 0.75f, 0.25f};
extern const SubTexture BoxRoundCenter{0.25f, 0.25f, 0.75f, 0.75f};
extern const SubTexture BoxRoundBottomSide{0.25f, 0.75f, 0.75f, 1.0f};

CanvasRoundRect::CanvasRoundRect(RenderList* list) : CanvasBase(list) {}
CanvasRoundRect::~CanvasRoundRect() = default;

void CanvasRoundRect::Draw(const aw::ui::Rect& rect, bool filled) {
    Draw(
        static_cast<float>(rect.x),
        static_cast<float>(rect.y),
        static_cast<float>(ui::detail::addPixels(rect.x, rect.w)),
        static_cast<float>(ui::detail::addPixels(rect.y, rect.h)),
        filled);
}

void CanvasRoundRect::Draw(float x0, float y0, float x1, float y1, bool filled) {
    CanvasResources* res = m_list->GetCanvasResources();
    m_list->BindTexture(filled ? res->boxRoundFill.Get() : res->boxRoundOutline.Get());

    const SubTexture& tlUv = m_roundTL ? BoxRoundTopLeft : BoxRoundSideLeft;
    const SubTexture& trUv = m_roundTR ? BoxRoundTopRight : BoxRoundSideRight;
    const SubTexture& blUv = m_roundBL ? BoxRoundBottomLeft : BoxRoundSideLeft;
    const SubTexture& brUv = m_roundBR ? BoxRoundBottomRight : BoxRoundSideRight;

    unsigned int vertCount = 54u;
    if (!filled) {
        if (!m_roundTL) vertCount += 6u;
        if (!m_roundTR) vertCount += 6u;
        if (!m_roundBL) vertCount += 6u;
        if (!m_roundBR) vertCount += 6u;
    }

    void* rawVerts = nullptr;
    m_list->DrawDynamicVertexPtr(PrimitiveType::Triangles, kVertex2DFormat, rawVerts, vertCount, sizeof(Vertex2D));
    auto* verts = static_cast<Vertex2D*>(rawVerts);
    auto* cur = verts;

    const float r = m_roundFactor;
    const auto emitPatch = [&](float px0, float py0, float px1, float py1, const SubTexture& st) {
        VertexUtils::GenerateRect(cur, {px0, py0}, {px1, py1}, m_color, {st.u0, st.v0}, {st.u1, st.v1});
        cur += 6;
    };

    emitPatch(x0, y0, x0 + r, y0 + r, tlUv);
    emitPatch(x1 - r, y0, x1, y0 + r, trUv);
    emitPatch(x0 + r, y0, x1 - r, y0 + r, BoxRoundTopSide);

    emitPatch(x0, y0 + r, x0 + r, y1 - r, BoxRoundSideLeft);
    emitPatch(x1 - r, y0 + r, x1, y1 - r, BoxRoundSideRight);
    emitPatch(x0 + r, y0 + r, x1 - r, y1 - r, BoxRoundCenter);

    emitPatch(x0, y1 - r, x0 + r, y1, blUv);
    emitPatch(x1 - r, y1 - r, x1, y1, brUv);
    emitPatch(x0 + r, y1 - r, x1 - r, y1, BoxRoundBottomSide);

    if (!filled) {
        if (!m_roundTL) emitPatch(x0, y0, x0 + r, y0 + r, BoxRoundTopSide);
        if (!m_roundTR) emitPatch(x1 - r, y0, x1, y0 + r, BoxRoundTopSide);
        if (!m_roundBL) emitPatch(x0, y1 - r, x0 + r, y1, BoxRoundBottomSide);
        if (!m_roundBR) emitPatch(x1 - r, y1 - r, x1, y1, BoxRoundBottomSide);
    }

    PostProcessVertex(verts, vertCount);
}

void CanvasRoundRect::SetRoundCorners(bool tl, bool tr, bool bl, bool br) {
    m_roundTL = tl;
    m_roundTR = tr;
    m_roundBL = bl;
    m_roundBR = br;
}

void CanvasRoundRect::SetRoundFactor(float radius) {
    m_roundFactor = radius;
}

} // namespace aw::gfx
