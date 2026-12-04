#include "button.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/font.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {
Button::Button(ObjectBase* parent) : Object(parent) {
    rect.w = 128;
    rect.h = 32;
}

bool Button::AllowVarHelper() { return false; }

void Button::Update(ObjectUpdate& update) {
    const Rect box = CalcRect(update);
    if (box.IsOver(update.cursor)) {
        if (update.input->IsButtonPressed(hk::Button::Mouse1) && callback) callback(callbackArgument);
        hover = update.input->IsButtonDown(hk::Button::Mouse1)
            ? std::max(-1.0f, hover - update.deltaSeconds * 100.0f)
            : std::min(1.0f, hover + update.deltaSeconds * 60.0f);
    } else {
        hover -= hover * 5.0f * update.deltaSeconds;
    }
    auto* list = &update.render->GetRenderList();
    if (hover > 0) {
        gfx::CanvasBoxShadow shadow(list);
        shadow.SetColor({0, 0, 0, static_cast<uint8_t>(hover * 127.0f)});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
        shadow.DrawOutline(box);
    }
    gfx::CanvasRoundRect face(list);
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
    auto shade = static_cast<uint8_t>(50.0f + hover * 15.0f);
    face.SetColor({shade, shade, shade, 255});
    face.Draw(box, true);
    face.SetColor({255, 255, 255, 20});
    face.Draw(box, false);
    gfx::CanvasText label(list, update.resources->headerButtonFont.Get());
    label.SetText(name.c_str());
    label.Draw(box, gfx::CanvasTextAlign::Center);
    update.origin = {box.x, box.y + box.h};
}
} // namespace aw::ui
