#include "checkbox.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

namespace aw::ui {
Checkbox::Checkbox(ObjectBase* parent) : Object(parent) { rect.h = 24; }

std::string Checkbox::Save() { return button.checked ? "\"On\"" : "\"Off\""; }
void Checkbox::SetDefault() { defaultValue = button.checked; }
void Checkbox::Reset() {
    button.checked = defaultValue;
    button.checkAmount = static_cast<float>(defaultValue);
}

void Checkbox::Load(std::string_view value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
        value = value.substr(1, value.size() - 2);
    if (value.empty()) return;
    if (aw::AnsiLowerCompare(value, "on") || value.front() == '1') button.checked = true;
    else if (aw::AnsiLowerCompare(value, "off") || value.front() == '0') button.checked = false;
    else return;
    button.checkAmount = static_cast<float>(button.checked);
}

void Checkbox::Update(ObjectUpdate& update) {
    UpdateChildren(update, false);
    const Rect box = CalcRect(update);
    const int size = box.h - update.CalcDpi(6);
    button.bounds = {box.x, box.y, size, size};
    button.Update(update);
    auto* list = &update.render->GetRenderList();
    Coord pos{box.x + size + update.CalcDpi(8), box.y + size / 2};
    gfx::CanvasText label(list, update.resources->semiboldFont.Get());
    label.SetText(name.c_str());
    label.DrawAlign(pos, gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
    update.origin = {box.x, box.y};
    if (!description.empty()) {
        pos.x = box.x;
        pos.y += update.CalcDpi(8) + label.GetHeight();
        gfx::CanvasText detail(list, update.resources->labelFont.Get());
        detail.SetText(description.c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.SetRichTextEnabled(true);
        detail.Draw(pos);
        update.origin.y += update.CalcDpi(14);
    } else {
        update.origin.y -= update.CalcDpi(4);
    }
    update.origin.y += box.h;
}
} // namespace aw::ui
