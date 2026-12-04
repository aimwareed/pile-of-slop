#include "keybox.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace aw::ui {
Keybox::Keybox(ObjectBase* parent) : Object(parent) {
    rect.h = 24;
    if (rect.w == automatic) rect.w = detail::subtractPixels(parent->GetRect().w, 16);
}
bool Keybox::AllowVarHelper() { return false; }
void Keybox::Reset() { value = defaultValue; }
void Keybox::SetDefault() { defaultValue = value; }
std::string Keybox::Save() { return std::to_string(static_cast<unsigned>(value)); }
void Keybox::Load(std::string_view text) {
    value = static_cast<hk::Button>(std::clamp(std::atoi(std::string(text).c_str()), 0, 255));
}

void Keybox::Update(ObjectUpdate& update) {
    const Rect row = CalcRect(update);
    update.origin = {row.x, row.y};
    Rect key = row;
    key.w /= 4;
    key.x += 3 * key.w;
    key.h -= key.h / 2;
    key.y -= update.CalcDpi(2);
    auto* list = &update.render->GetRenderList();
    if (!name.empty()) {
        gfx::CanvasText title(list, update.resources->semiboldFont.Get());
        title.SetText(name.c_str());
        title.Draw(update.origin);
        update.origin.y += title.GetHeight();
    }
    if (!description.empty()) {
        if (!name.empty()) update.origin.y += update.CalcDpi(8);
        gfx::CanvasText detail(list, update.resources->labelFont.Get());
        detail.SetText(description.c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.Draw(update.origin);
        update.origin.y += detail.GetHeight();
    }
    const bool over = key.IsOver(update.cursor);
    if (!capturing && over && update.input->IsButtonPressed(hk::Button::Mouse1)) {
        capturing = true;
        update.input->SetLastButtonPressed(hk::Button::None);
        update.context->objectMgr->SetObjectLock(this);
    }
    if (capturing) {
        auto pressed = update.input->GetLastButtonPressed();
        if (pressed != hk::Button::None) {
            capturing = false;
            value = pressed == static_cast<hk::Button>(27) ? hk::Button::None : pressed;
            auto* manager = update.context->objectMgr;
            if (manager->locked == this) manager->SetObjectLock(nullptr);
        }
    }
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, 127});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(key);
    gfx::CanvasRoundRect face(list);
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    float intensity;
    if (capturing) {
        animation = std::fmod(animation + update.deltaSeconds, 1.f);
        intensity = 50.f + std::min(animation, 1.f - animation) * 400.f;
    } else {
        animation = std::clamp(animation + (over ? 15.f : -7.5f) * update.deltaSeconds, 0.7f, 0.85f);
        intensity = animation * 255.f;
    }
    const auto shade = static_cast<uint8_t>(intensity);
    face.SetColor({shade, shade, shade, 255});
    face.Draw(key, true);
    face.SetColor({255, 255, 255, 50});
    face.Draw(key, false);
    gfx::CanvasText caption(list, update.resources->labelFont.Get());
    caption.SetColor({30, 30, 30, 255});
    caption.SetText(capturing ? "[ ? ]" : update.input->GetButtonName(value));
    caption.Draw(key, gfx::CanvasTextAlign::Center);
}
} // namespace aw::ui
