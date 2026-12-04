#include "combobox.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "window.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {
Combobox::Combobox(ObjectBase* parent) : Object(parent) { rect.h = 40; }
int Combobox::GetValue() { return value; }
void Combobox::SetDefault() { defaultValue = value; }
void Combobox::Reset() { SetValue(defaultValue); }

void Combobox::SetDefaultValue(int index) {
    defaultValue = index;
    SetValue(index);
}

void Combobox::SetValue(int index) {
    const int last = std::max(0, static_cast<int>(options.size()) - 1);
    value = std::clamp(index, 0, last);
    if (onChange) onChange(callbackArgument);
}

void Combobox::SetOptions(const std::vector<std::string>& values) {
    options = values;
    optionAnimation.resize(values.size(), 0.0f);
}

std::string Combobox::Save() {
    return "\"" + options[value] + "\"";
}

void Combobox::Load(std::string_view text) {
    std::string label(text);
    if (label.size() >= 2 && label.front() == '"' && label.back() == '"') {
        label.erase(0, 1);
        label.pop_back();
    }
    for (unsigned int i = 0; i < options.size(); ++i) {
        if (aw::AnsiLowerCompare(options[i], label)) {
            SetValue(i);
            return;
        }
    }
}

void Combobox::Update(ObjectUpdate& update) {
    UpdateChildren(update, false);
    Rect box = CalcRect(update);
    if (!description.empty()) box.h += update.CalcDpi(14);
    auto& list = update.render->GetRenderList();
    if (openAmount > 0 && update.window) {
        update.window->QueueTopmostObject({this, update.origin, {0, list.GetScissor().y,
            update.render->GetScreenWidth(), update.render->GetScreenHeight()}});
        update.origin = {box.x, box.y + box.h};
        return;
    }
    update.origin = {box.x, box.y};
    const int height = update.CalcDpi(20);
    const int rowHeight = update.CalcDpi(24);
    Rect field{box.x, box.y + box.h - height, box.w, height};
    const bool over = field.IsOver(update.cursor);
    auto animate = [&](float prior, bool active) {
        return active ? std::min(1.0f, prior + update.deltaSeconds * 15.0f)
                      : std::max(0.0f, prior - update.deltaSeconds * 7.5f);
    };
    hover = animate(hover, open || over);
    const int count = static_cast<int>(options.size());
    const bool scrolling = count > 8;
    Rect content{field.x, field.y + height, field.w, rowHeight * count};
    Rect viewport = content;
    if (scrolling) {
        viewport.h = 8 * rowHeight;
        scroll.SetRect(viewport, content);
    }
    if (update.input->IsButtonPressed(hk::Button::Mouse1)) {
        if (open) {
            Rect choices = content;
            if (scrolling) {
                choices.x += scroll.offset.x;
                choices.y += scroll.offset.y;
                choices.w -= update.CalcDpi(16);
            }
            bool keepOpen = false;
            if (!scrolling || viewport.IsOver(update.cursor)) {
                if (choices.IsOver(update.cursor)) SetValue((update.cursor.y - choices.y) / rowHeight);
                else keepOpen = scrolling && content.IsOver(update.cursor);
            }
            if (!keepOpen) {
                if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
                open = false;
            }
        } else if (over) {
            open = true;
            update.objectMgr->SetObjectLock(this);
        }
    }
    openAmount = animate(openAmount, open);
    gfx::CanvasBoxShadow shadow(&list);
    shadow.SetColor({0, 0, 0, static_cast<uint8_t>(hover * 127.0f)});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(field);
    gfx::CanvasRoundRect face(&list);
    face.SetRoundCorners(true, true, openAmount <= 0.25f, openAmount <= 0.25f);
    face.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    const auto shade = static_cast<uint8_t>(hover * 50.0f + 200.0f);
    face.SetColor({shade, shade, shade, 255});
    face.Draw(field, true);
    face.SetColor({255, 255, 255, 50});
    face.Draw(field, false);
    gfx::CanvasText title(&list, update.resources->semiboldFont.Get());
    title.SetText(name.c_str());
    title.Draw(update.origin);
    if (!description.empty()) {
        gfx::CanvasText detail(&list, update.resources->labelFont.Get());
        detail.SetText(description.c_str());
        detail.SetColor({160, 160, 160, 255});
        detail.Draw(Coord{box.x, box.y + update.CalcDpi(8) + title.GetHeight()});
    }
    if (value >= 0 && value < count) {
        gfx::CanvasText label(&list, update.resources->labelFont.Get());
        label.SetText(options[value].c_str());
        label.SetColor({4, 4, 4, 255});
        label.Draw(field, gfx::CanvasTextAlign::Left);
    }
    gfx::CanvasRect arrow(&list, update.resources->dropdownArrow.Get());
    arrow.SetColor({127, 127, 127, 255});
    arrow.DrawFilled({field.x + field.w - height, field.y, height, height});

    const auto savedClip = list.GetScissor();
    const float slide = (openAmount - 1.0f) * viewport.h;
    const bool animating = openAmount > 0 && openAmount < 1;
    const bool clipped = scrolling || animating;
    if (clipped) {
        auto visible = gfx::Scissor(viewport);
        visible.h += static_cast<int>(slide);
        list.SetScissor(visible);
        if (scrolling) {
            content.x += scroll.offset.x;
            content.y += scroll.offset.y;
        }
    }
    auto& mod = list.ColorModulation();
    const bool transform = animating && mod.r == 1 && mod.g == 1 && mod.b == 1 && mod.a == 1 && list.HasIdentityTransform2D();
    if (transform) {
        auto matrix = Matrix2x3::Identity;
        matrix.m[1][2] = slide;
        list.SetTransform2D(matrix, false);
        mod = {1, 1, 1, openAmount};
    }
    if (openAmount <= 0) {
        std::fill(optionAnimation.begin(), optionAnimation.end(), 0.0f);
    } else {
        const int radius = update.CalcDpi(32);
        const auto clip = list.GetScissor();
        if (clipped) list.SetScissor({clip.x - radius, clip.y, clip.w + 2 * radius, clip.h + radius});
        gfx::CanvasBoxShadow popupShadow(&list);
        popupShadow.SetRadius(static_cast<float>(radius));
        popupShadow.SetColor({0, 0, 0, 127});
        popupShadow.DrawOutline(viewport);
        list.SetScissor(clip);
        gfx::CanvasRoundRect popup(&list);
        popup.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
        popup.SetRoundCorners(false, false, true, true);
        popup.SetColor({31, 31, 31, 240});
        popup.Draw(viewport, true);
        popup.SetColor({255, 255, 255, 20});
        popup.Draw(viewport, false);
        for (int i = 0; i < static_cast<int>(options.size()); ++i) {
            Rect row{content.x, content.y + i * rowHeight, content.w, rowHeight};
            if (row.y + row.h < viewport.y || row.y > viewport.y + viewport.h) {
                optionAnimation[i] = 0;
                continue;
            }
            if (scrolling) row.w -= update.CalcDpi(16);
            auto& amount = optionAnimation[i];
            amount = animate(amount, row.IsOver(update.cursor));
            if (amount > 0) {
                gfx::CanvasRoundRect hilite(&list);
                const bool last = i + 1 == static_cast<int>(options.size());
                hilite.SetRoundCorners(false, false, last, last);
                hilite.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
                hilite.SetColor(gfx::InterpolateColor({200, 200, 200, 0}, {200, 200, 200, 30}, amount).ToColor());
                hilite.Draw(row, true);
            }
            gfx::CanvasText label(&list, update.resources->labelFont.Get());
            label.SetText(options[i].c_str());
            label.SetColor({255, 255, 255, 255});
            label.Draw(row, gfx::CanvasTextAlign::Left);
        }
    }
    if (scrolling && open) scroll.Update(update);
    if (clipped) list.SetScissor(savedClip);
    if (transform) {
        mod = {1, 1, 1, 1};
        list.SetTransform2D(Matrix2x3::Identity, true);
    }
    update.origin.y += box.h;
}
} // namespace aw::ui
