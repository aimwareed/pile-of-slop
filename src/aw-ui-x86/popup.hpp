#pragma once
#include "objectupdate.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include <algorithm>

namespace aw::ui::detail {
// The tab and variable context menus share these drawing operations.
template<class DrawRows>
void drawPopup(ObjectUpdate& update, Rect bounds, float amount, int pivotX, DrawRows drawRows,
               int shadowRadius = 16, unsigned char shadowAlpha = 150) {
    Rect padded = bounds;
    padded.Padding(update.CalcDpi(64));
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(padded), false);
    auto& list = update.render->GetRenderList();
    auto& mod = list.ColorModulation();
    const bool animate = amount < 1 && list.HasIdentityTransform2D() &&
                         mod.r == 1 && mod.g == 1 && mod.b == 1 && mod.a == 1;
    if (animate) {
        mod = {1, 1, 1, amount};
        Matrix2x3 mat;
        mat.m[0][0] = mat.m[1][1] = amount;
        mat.m[0][2] = pivotX * (1.0f - amount);
        mat.m[1][2] = bounds.y * (1.0f - amount);
        list.SetTransform2D(mat, false);
    }
    gfx::CanvasBoxShadow shadow(&list);
    shadow.SetRadius(static_cast<float>(update.CalcDpi(shadowRadius)));
    shadow.SetColor({0, 0, 0, shadowAlpha});
    shadow.DrawOutline(bounds);
    gfx::CanvasRoundRect panel(&list);
    panel.SetColor({50, 50, 50, 230});
    panel.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
    panel.Draw(bounds, true);
    drawRows();
    if (animate) {
        mod = {1, 1, 1, 1};
        list.SetTransform2D(Matrix2x3::Identity, true);
    }
}

inline void drawMenuRow(ObjectUpdate& update, Rect row, float& hover, const char* text,
                        gfx::Font* font, gfx::ColorF color) {
    hover = row.IsOver(update.cursor) ? std::min(1.0f, hover + update.deltaSeconds * 15.0f)
                                      : std::max(0.0f, hover - update.deltaSeconds * 7.5f);
    auto& list = update.render->GetRenderList();
    gfx::CanvasRoundRect face(&list);
    face.SetColor(gfx::InterpolateColor({100, 100, 100, 0}, {100, 100, 100, 100}, hover).ToColor());
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
    face.Draw(row, true);
    gfx::CanvasText caption(&list, font);
    caption.SetText(text);
    caption.SetColor(gfx::InterpolateColor(color, {255, 57, 11, 255}, hover).ToColor());
    caption.Draw(row, gfx::CanvasTextAlign::Left);
}
} // namespace aw::ui::detail
