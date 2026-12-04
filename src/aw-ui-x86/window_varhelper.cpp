#include "window.hpp"
#include "bind.hpp"
#include "checkbox.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "popup.hpp"
#include "resources.hpp"
#include "../aw-core-x86/clipboard.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <cmath>

namespace aw::ui {
void Window::DrawVarHelper(ObjectUpdate& update) {
    const float delta = update.deltaSeconds;
    helperAmount = helperOpen ? std::min(1.0f, helperAmount + delta * 15.0f)
                              : std::max(0.0f, helperAmount - delta * 7.5f);
    if (!helperOpen && helperAmount <= 0) {
        std::fill_n(helperHover, 4, 0.0f);
        return;
    }
    auto& binds = *context->binds;
    auto& input = *update.input;
    auto& list = update.render->GetRenderList();
    const int height = update.CalcDpi(24);
    static std::vector<std::string> options{"Unbind", "Bind Hold", "Bind Toggle", "Copy Name"};
    const int gap = update.CalcDpi(4);
    const auto rowCount = static_cast<int>(options.size());
    const Rect popup{helperAnchor.x + helperAnchor.w + gap, helperAnchor.y, update.CalcDpi(80), rowCount * height};
    auto close = [&] {
        helperOpen = false;
        if (update.objectMgr->locked == helperObject) update.objectMgr->SetObjectLock(nullptr);
    };
    if (helperOpen) {
        if (helperKey == hk::Button::None) {
            if (capturingBind) {
                auto key = input.GetLastButtonPressed();
                if (key != static_cast<hk::Button>(27)) helperKey = key;
            } else if (helperAction == 2 || helperAction == 3) {
                input.SetLastButtonPressed(hk::Button::None);
                capturingBind = true;
            }
        }
        if (!capturingBind && !helperJustOpened &&
            (input.IsButtonPressed(hk::Button::Mouse1) || input.IsButtonPressed(hk::Button::Mouse2))) {
            helperAction = popup.IsOver(update.cursor) ? (update.cursor.y - popup.y) / height + 1 : 0;
            if (helperAction == 1) {
                binds.RemoveBind(helperObject->boundButton, helperObject->fullName);
                helperObject->boundButton = hk::Button::None;
                close();
            } else if (helperAction == 4) {
                aw::nt::CopyToClipboard(helperObject->fullName);
                close();
            } else if (!helperAction) close();
        }
    }
    if (capturingBind && helperKey != hk::Button::None && bindValueCount < 2) {
        if (helperObject->GetType() == Checkbox::typeId) {
            bindValues[0] = "Off";
            bindValues[1] = "On";
            bindValueCount = 2;
        } else {
            Rect prompt = helperAnchor;
            prompt.h = height;
            const float wave = std::fabs(std::sin(update.elapsedSeconds * 4.0f) * 8.0f);
            prompt.y = static_cast<int>(prompt.y - (update.CalcDpi(wave) + static_cast<float>(height + gap)));
            Rect padded = prompt;
            padded.Padding(update.CalcDpi(64));
            gfx::AutoScissorScope clip(update.render, gfx::Scissor(padded), false);
            gfx::CanvasBoxShadow shadow(&list);
            shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
            shadow.SetColor({200, 200, 200, 100});
            shadow.DrawOutline(prompt);
            const bool over = prompt.IsOver(update.cursor);
            gfx::CanvasRoundRect panel(&list);
            panel.SetColor(over ? gfx::Color{50, 50, 50, 230} : gfx::Color{80, 80, 80, 230});
            panel.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
            panel.Draw(prompt, true);
            gfx::CanvasText text(&list, update.resources->labelFont.Get());
            if (helperAction == 3) text.SetText(bindValueCount ? "Select on untoggle option" : "Select on toggle option");
            else text.SetText(bindValueCount ? "Select on release option" : "Select on press option");
            text.Draw(prompt, gfx::CanvasTextAlign::Left);
            if (over && input.IsButtonPressed(hk::Button::Mouse1)) {
                auto value = helperObject->Save();
                if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
                    value = value.substr(1, value.size() - 2);
                bindValues[bindValueCount ^ 1] = value;
                ++bindValueCount;
            }
        }
        if (bindValueCount == 2) {
            binds.RemoveBind(helperObject->boundButton, helperObject->fullName);
            helperObject->boundButton = helperKey;
            if (helperAction == 2) binds.AddBindHold(helperKey, helperObject->fullName, bindValues);
            else binds.AddBindToggle(helperKey, helperObject->fullName, bindValues);
            capturingBind = false;
            update.context->state105 = 1;
            close();
        }
    }
    detail::drawPopup(update, popup, helperAmount, popup.x, [&] {
        const auto key = helperObject->boundButton;
        const bool held = key != hk::Button::None && binds.IsBindHold(key, helperObject->fullName);
        const bool toggled = key != hk::Button::None && binds.IsBindToggle(key, helperObject->fullName);
        for (int i = 0; i < rowCount; ++i) {
            Rect row{popup.x, popup.y + i * height, popup.w, height};
            const bool selected = helperAction == i + 1;
            const bool capture = capturingBind && selected;
            gfx::ColorF color = selected ? gfx::ColorF{230, 30, 10, 255} : gfx::ColorF{255, 255, 255, 255};
            if ((held && i == 1) || (toggled && i == 2) || (capture && helperKey != hk::Button::None))
                color = {61, 222, 37, 255};
            if (!capture) {
                detail::drawMenuRow(update, row, helperHover[i], options[i].c_str(), update.resources->labelFont.Get(), color);
                continue;
            }
            auto& phase = helperHover[i];
            phase += delta;
            if (phase > 1.0f) phase = std::min(1.0f, phase - 1.0f);
            const auto gray = static_cast<uint8_t>(std::min(phase, 1.0f - phase) * 400.0f + 50.0f);
            gfx::CanvasRoundRect flash(&list);
            flash.SetColor({gray, gray, gray, 127});
            flash.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
            flash.Draw(row, true);
            const auto keyLabel = helperKey == hk::Button::None ? std::string("[ ? ]") :
                                  "[ " + std::string(input.GetButtonName(helperKey)) + " ]";
            gfx::CanvasText text(&list, update.resources->labelFont.Get());
            text.SetText(keyLabel.c_str());
            text.SetColor(color.ToColor());
            text.Draw(row, gfx::CanvasTextAlign::Left);
        }
    });
    helperJustOpened = false;
}
} // namespace aw::ui
