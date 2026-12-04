#include "antiaimselect.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/resources.hpp"
#include <algorithm>
#include <cmath>
#include <fmt/format.h>

namespace aw::csgo::ui {
using aw::ui::ObjectUpdate;
using aw::ui::Rect;
using gfx::CanvasTextAlign;

void AntiAimSelection::UpdateButtons(ObjectUpdate& update, const Rect& bounds) {
    Rect buttons[]{{bounds.x, bounds.y, bounds.h, bounds.h},
                   {bounds.x + bounds.w - bounds.h, bounds.y, bounds.h, bounds.h}};
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    for (int i = 0; i < 2; ++i) {
        if (buttons[i].IsOver(update.cursor) && !dragging) {
            buttonHover[i] = std::min(1.0f, buttonHover[i] + update.deltaSeconds * 15);
            if (update.input->IsButtonPressed(aw::hk::Button::Mouse1)) {
                int index = static_cast<int>(style) + (i ? 1 : -1);
                style = static_cast<AntiAimStyle>(std::clamp(index, 0, 4));
            }
        } else buttonHover[i] = std::max(0.0f, buttonHover[i] - update.deltaSeconds * 7.5f);
        gfx::CanvasRoundRect highlight(list);
        highlight.SetColor({255, 255, 255, static_cast<uint8_t>(buttonHover[i] * 50)});
        highlight.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
        highlight.Draw(buttons[i], true);
    }
    gfx::CanvasRect left(list, update.resources->carouselButton.Get());
    left.SetUVScale(-1, 1);
    left.DrawFilled(buttons[0]);
    gfx::CanvasRect right(list, update.resources->carouselButton.Get());
    right.DrawFilled(buttons[1]);
    gfx::CanvasText label(list, update.resources->semiboldFont.Get());
    label.SetText(AntiAimStyleName[static_cast<int>(style)]);
    label.DrawAlign(float(bounds.x + bounds.w / 2), float(bounds.y + bounds.h / 2), CanvasTextAlign::Center, CanvasTextAlign::Center);
}

void AntiAimSelection::DrawRadius(ObjectUpdate& update, Rect& circle, Rect& bounds, float cx, float cy) {
    if (hover <= 0 || style == AntiAimStyle::Off || style == AntiAimStyle::Spinbot) return;
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    auto alpha = static_cast<uint8_t>(hover * 255);
    gfx::Color red{255, 38, 38, alpha}, white{255, 255, 255, alpha};
    const float x = float(bounds.x + bounds.w / 2), y = float(bounds.y);
    const float unit = update.CalcDpi(1.0f), arm = update.CalcDpi(8.0f);
    gfx::CanvasRoundRect mark(list);
    mark.SetColor(red);
    mark.SetRoundFactor(unit);
    mark.Draw(x - unit, y - unit, x + unit, y + unit, true);
    mark.Draw(x - arm, y - unit, x - 2 * unit, y + unit, true);
    mark.Draw(x + 2 * unit, y - unit, x + arm, y + unit, true);
    mark.Draw(x - unit, y - arm, x + unit, y - 2 * unit, true);
    mark.Draw(x - unit, y + 2 * unit, x + unit, y + arm, true);
    if (direction != 0) {
        aw::ui::Coord pos{static_cast<int>(x), bounds.y};
        if (direction == 1) pos.x -= update.CalcDpi(32);
        if (direction == 2) pos.x += update.CalcDpi(32);
        gfx::CanvasText edge(list, update.resources->semiboldFont.Get());
        edge.SetText("Edge");
        edge.SetColor(white);
        edge.DrawAlign(pos, CanvasTextAlign::Center, CanvasTextAlign::Bottom);
        float edgeY = float(pos.y + update.CalcDpi(8));
        float halfWidth = float(update.CalcDpi(16));
        mark.Draw(pos.x - halfWidth, edgeY - unit, pos.x + halfWidth, edgeY + unit, true);
    }

    const float radius = circle.w * 0.5f;
    float radians = DegToRad(180.0f);
    const float step = angle < 0 ? -DegToRad(1.0f) : DegToRad(1.0f);
    for (int i = 0; i < static_cast<int>(std::fabs(angle)); ++i) {
        const float next = radians + step;
        gfx::CanvasLine arc(list);
        arc.SetColor(red);
        arc.Draw(cx + radius * std::sin(radians), cy + radius * std::cos(radians),
                 cx + radius * std::sin(next), cy + radius * std::cos(next));
        radians = next;
    }
    aw::ui::Coord pos{static_cast<int>(cx + radius * std::sin(radians)),
                      static_cast<int>(cy + radius * std::cos(radians)) - update.CalcDpi(2)};
    gfx::CanvasText value(list, update.resources->labelFont.Get());
    auto text = fmt::format("{:g}°", angle);
    value.SetText(text.c_str());
    value.SetColor(white);
    value.DrawAlign(pos, CanvasTextAlign::Center, CanvasTextAlign::Bottom);
}
}
