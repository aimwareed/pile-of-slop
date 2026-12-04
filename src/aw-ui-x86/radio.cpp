#include "radio.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {
Radio::Radio(ObjectBase* parent) : Object(parent) { rect.h = 24; }
int Radio::GetValue() { return value; }
void Radio::Reset() { value = defaultValue; }
void Radio::SetDefault() { defaultValue = value; }
void Radio::SetDefaultValue(int index) {
    defaultValue = index;
    const int last = static_cast<int>(options.size()) - 1;
    value = index > last ? last : std::max(0, index);
}

std::string Radio::Save() { return "\"" + options[value] + "\""; }
void Radio::Load(std::string_view text) {
    if (text.size() >= 2 && text.front() == '"' && text.back() == '"') text = text.substr(1, text.size() - 2);
    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        if (aw::AnsiLowerCompare(options[i], text)) {
            value = i;
            break;
        }
    }
}

void Radio::DrawOption(ObjectUpdate& update, int index, const Rect& box) {
    auto* list = &update.render->GetRenderList();
    const float amount = hover[index];
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, static_cast<uint8_t>(amount * 127)});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(box);
    gfx::CanvasRoundRect circle(list);
    circle.SetRoundFactor(static_cast<float>(box.w / 2));
    const auto shade = static_cast<uint8_t>(static_cast<int>(amount * 50) + 50);
    circle.SetColor({shade, shade, shade, 255});
    circle.Draw(box, true);
    circle.SetColor({255, 255, 255, 50});
    circle.Draw(box, false);
    if (checkAmount[index] > 0) {
        Rect center = box;
        const int inset = update.CalcDpi(4);
        center.Margin(inset + static_cast<int>((update.CalcDpi(3) - inset) * amount));
        gfx::CanvasRoundRect dot(list);
        dot.SetColor({255, 255, 255, static_cast<uint8_t>(checkAmount[index] * 255)});
        dot.SetRoundFactor(static_cast<float>(center.w / 2));
        dot.Draw(center, true);
    }
    Coord pos{box.x + box.w + update.CalcDpi(8), box.y + box.h / 2};
    const bool hasDetail = index < static_cast<int>(descriptions.size()) && !descriptions[index].empty();
    if (hasDetail) pos.y -= update.CalcDpi(4);
    gfx::CanvasText label(list, update.resources->semiboldFont.Get());
    label.SetText(options[index].c_str());
    label.DrawAlign(pos, gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
    update.origin.y += box.h;
    if (hasDetail) {
        pos.y += label.GetHeight() + update.CalcDpi(5);
        gfx::CanvasText detail(list, update.resources->labelFont.Get());
        detail.SetText(descriptions[index].c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.DrawAlign(pos, gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
        update.origin.y += update.CalcDpi(10);
    }
}

void Radio::UpdateOptions(ObjectUpdate& update) {
    const int size = update.CalcDpi(18);
    auto animate = [&](float prior, bool on) {
        return on ? std::min(1.f, prior + update.deltaSeconds * 15.f)
                  : std::max(0.f, prior - update.deltaSeconds * 7.5f);
    };
    for (int i = 0; i < static_cast<int>(options.size()); ++i) {
        Rect box{update.origin.x, update.origin.y, size, size};
        if (i < static_cast<int>(descriptions.size()) && !descriptions[i].empty()) box.y += update.CalcDpi(4);
        const bool over = box.IsOver(update.cursor);
        hover[i] = animate(hover[i], over);
        if (over && update.input->IsButtonPressed(hk::Button::Mouse1)) value = i;
        checkAmount[i] = animate(checkAmount[i], value == i);
        DrawOption(update, i, box);
        if (i + 1 < static_cast<int>(options.size())) update.origin.y += update.CalcDpi(8);
    }
}

void Radio::Update(ObjectUpdate& update) {
    UpdateChildren(update, false);
    const Rect box = CalcRect(update);
    update.origin = {box.x, box.y};
    if (hover.size() != options.size()) {
        hover.resize(options.size());
        checkAmount.resize(options.size());
        if (static_cast<unsigned>(value) < checkAmount.size()) checkAmount[value] = 1;
    }
    auto* list = &update.render->GetRenderList();
    if (!name.empty()) {
        gfx::CanvasText label(list, update.resources->semiboldFont.Get());
        label.SetText(name.c_str());
        label.Draw(update.origin);
        update.origin.y += label.GetHeight() + update.CalcDpi(8);
    }
    if (!description.empty()) {
        gfx::CanvasText detail(list, update.resources->labelFont.Get());
        detail.SetText(description.c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.Draw(update.origin);
        update.origin.y += detail.GetHeight() + update.CalcDpi(8);
    }
    UpdateOptions(update);
}
} // namespace aw::ui
