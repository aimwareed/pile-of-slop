#include "multibox.hpp"
#include "checkbox.hpp"
#include "colorpicker.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "window.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {
Multibox::Multibox(ObjectBase* parent) : Object(parent) { rect.h = 40; }
bool Multibox::AllowVarHelper() { return false; }

void Multibox::Update(ObjectUpdate& update) {
    Rect bounds = CalcRect(update);
    if (!description.empty()) bounds.h += update.CalcDpi(14);
    auto& list = update.render->GetRenderList();
    if (openAmount > 0 && update.window) {
        update.window->QueueTopmostObject({this, update.origin, {0, list.GetScissor().y,
            update.render->GetScreenWidth(), update.render->GetScreenHeight()}});
        update.origin = {bounds.x, bounds.y + bounds.h};
        return;
    }
    update.origin = {bounds.x, bounds.y};
    const int height = update.CalcDpi(20);
    Rect field{bounds.x, bounds.y + bounds.h - height, bounds.w, height};
    Rect popup{field.x, field.y + height, field.w, 0};
    auto visibleCheckbox = [](ObjectBase* child) {
        return child->GetType() == Checkbox::typeId && !child->GetFlag(ObjectFlag::Hidden);
    };
    auto rowHeight = [&](ObjectBase* child) {
        return update.CalcDpi(28) + (child->description.empty() ? 0 : update.CalcDpi(16));
    };
    for (auto* child : children) {
        if (visibleCheckbox(child)) popup.h += rowHeight(child);
    }
    auto animate = [&](float amount, bool active) {
        return active ? std::min(1.f, amount + update.deltaSeconds * 15.f)
                      : std::max(0.f, amount - update.deltaSeconds * 7.5f);
    };
    const bool over = field.IsOver(update.cursor);
    hover = animate(hover, open || over);
    if ((open || over) && update.input->IsButtonPressed(hk::Button::Mouse1)) {
        if (!open) {
            open = true;
            update.objectMgr->SetObjectLock(this);
        } else if (!popup.IsOver(update.cursor)) {
            bool pickerOpen = false;
            for (auto* child : children) {
                for (auto* item : child->children)
                    if (item->GetType() == ColorPicker::typeId && static_cast<ColorPicker*>(item)->open)
                        pickerOpen = true;
            }
            if (!pickerOpen) {
                open = false;
                if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
            }
        }
    }
    openAmount = animate(openAmount, open);
    gfx::CanvasBoxShadow shadow(&list);
    shadow.SetColor({0, 0, 0, static_cast<uint8_t>(hover * 127)});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(field);
    gfx::CanvasRoundRect face(&list);
    face.SetRoundCorners(true, true, openAmount <= 0.25f, openAmount <= 0.25f);
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    const auto shade = static_cast<uint8_t>(hover * 50 + 200);
    face.SetColor({shade, shade, shade, 255});
    face.Draw(field, true);
    face.SetColor({255, 255, 255, 50});
    face.Draw(field, false);
    gfx::CanvasText title(&list, update.resources->semiboldFont.Get());
    title.SetText(name.c_str());
    title.Draw(update.origin);
    if (!description.empty()) {
        gfx::CanvasText detail(&list, update.resources->labelFont.Get());
        detail.SetColor({160, 160, 160, 255});
        detail.SetText(description.c_str());
        detail.Draw(Coord{bounds.x, bounds.y + title.GetHeight() + update.CalcDpi(8)});
    }
    std::string summary;
    bool first = true;
    for (auto* child : children) {
        if (child->GetType() == Checkbox::typeId && static_cast<Checkbox*>(child)->button.checked &&
            !child->GetFlag(ObjectFlag::Disabled)) {
            if (!first) summary += ", ";
            first = false;
            summary += child->name;
        }
    }
    {
        auto textBox = field;
        textBox.Margin(update.CalcDpi(2));
        textBox.w -= textBox.h;
        gfx::AutoScissorScope clip(update.render, gfx::Scissor(textBox));
        gfx::CanvasText text(&list, update.resources->labelFont.Get());
        text.SetText(summary.c_str());
        text.SetColor({4, 4, 4, 255});
        text.Draw(field, gfx::CanvasTextAlign::Left);
    }
    for (auto* child : children) {
        if (child->GetType() != Checkbox::typeId) {
            const auto cursor = update.cursor;
            if (openAmount > 0) update.cursor.MakeInvalid();
            child->Update(update);
            update.cursor = cursor;
        }
    }
    const auto previousClip = list.GetScissor();
    const bool clipping = openAmount > 0 && openAmount < 1;
    auto& mod = list.ColorModulation();
    const bool transform = clipping && list.HasIdentityTransform2D() && mod.r == 1 && mod.g == 1 && mod.b == 1 && mod.a == 1;
    if (clipping) list.SetScissor(gfx::Scissor(popup));
    if (transform) {
        auto matrix = Matrix2x3::Identity;
        matrix.m[1][2] = (openAmount - 1.f) * popup.h;
        list.SetTransform2D(matrix, false);
        mod = {1, 1, 1, openAmount};
    }
    if (openAmount > 0) {
        gfx::CanvasBoxShadow popupShadow(&list);
        popupShadow.SetRadius(static_cast<float>(update.CalcDpi(32)));
        popupShadow.SetColor({0, 0, 0, 127});
        popupShadow.DrawOutline(popup);
        gfx::CanvasRoundRect panel(&list);
        panel.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
        panel.SetRoundCorners(false, false, true, true);
        panel.SetColor({31, 31, 31, 240});
        panel.Draw(popup, true);
        panel.SetColor({255, 255, 255, 20});
        panel.Draw(popup, false);
        int y = popup.y;
        for (auto* child : children) {
            if (!visibleCheckbox(child)) continue;
            ObjectChildUpdate scope(child, update, false, false);
            auto* checkbox = static_cast<Checkbox*>(child);
            const int size = update.CalcDpi(28);
            gfx::CanvasText label(&list, update.resources->labelFont.Get());
            label.SetText(checkbox->name.c_str());
            label.DrawAlign({field.x + size, y + size / 2}, gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
            if (!checkbox->description.empty()) {
                gfx::CanvasText detail(&list, update.resources->labelFont.Get());
                detail.SetText(checkbox->description.c_str());
                detail.SetColor({160, 160, 160, 255});
                detail.DrawAlign({field.x + update.CalcDpi(6), y + update.CalcDpi(33)},
                                 gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
            }
            auto& button = checkbox->button;
            button.bounds = {field.x, y, size, size};
            button.bounds.Margin(update.CalcDpi(6));
            button.Update(update);
            const auto origin = update.origin;
            update.origin = {button.bounds.x, button.bounds.y};
            for (auto* item : checkbox->children) {
                if (item->GetType() != ColorPicker::typeId) continue;
                auto* picker = static_cast<ColorPicker*>(item);
                if (update.object68 && picker->open)
                    picker->QueueTopmost(update, static_cast<Window*>(update.object68));
                else picker->Update(update);
            }
            update.origin = origin;
            y += rowHeight(checkbox);
        }
    }
    if (clipping) list.SetScissor(previousClip);
    if (transform) {
        mod = {1, 1, 1, 1};
        list.SetTransform2D(Matrix2x3::Identity, true);
    }
    gfx::CanvasRect arrow(&list, update.resources->dropdownArrow.Get());
    arrow.SetColor({127, 127, 127, 255});
    arrow.DrawFilled({field.x + field.w - height, field.y, height, height});
    update.origin.y += bounds.h;
}
} // namespace aw::ui
