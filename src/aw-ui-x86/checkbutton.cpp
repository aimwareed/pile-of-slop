#include "checkbutton.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui::component {
void CheckButton::Update(ObjectUpdate& update) {
    if (bounds.IsOver(update.cursor)) {
        hover = std::min(1.0f, hover + update.deltaSeconds * 15.0f);
        if (update.input->IsButtonPressed(hk::Button::Mouse1)) checked = !checked;
    } else {
        hover = std::max(0.125f, hover - update.deltaSeconds * 7.5f);
    }
    checkAmount = checked ? std::min(1.0f, checkAmount + update.deltaSeconds * 15.0f)
                          : std::max(0.0f, checkAmount - update.deltaSeconds * 7.5f);
    Draw(update);
}

void CheckButton::Draw(ObjectUpdate& update) {
    auto* list = &update.render->GetRenderList();
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, static_cast<uint8_t>(hover * 127.0f)});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(bounds);
    gfx::CanvasRoundRect face(list);
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    auto shade = static_cast<uint8_t>(static_cast<int>(hover * 50.0f) + 50);
    gfx::Color color{shade, shade, shade, 255};
    if (style == 1) {
        color = checked ? gfx::Color{62, 197, 33, 255} : gfx::Color{234, 26, 26, 255};
        color = (color.ToColorF() * std::max(0.7f, hover)).ToColor();
        color.a = 255;
    }
    face.SetColor(color);
    face.Draw(bounds, true);
    face.SetColor({255, 255, 255, 50});
    face.Draw(bounds, false);
    if (checkAmount > 0) {
        Rect mark = bounds;
        mark.Margin(static_cast<int>(-update.CalcDpi(2) * hover));
        gfx::CanvasRect image(list, update.resources->checkmark.Get());
        image.SetColor({255, 255, 255, static_cast<uint8_t>(checkAmount * 255.0f)});
        image.DrawFilled(mark);
    }
}
} // namespace aw::ui::component
