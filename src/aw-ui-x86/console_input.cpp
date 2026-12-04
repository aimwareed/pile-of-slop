#include "console.hpp"
#include "concommand.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cstring>

namespace aw::ui {
ConsoleInput::ConsoleInput(ObjectBase* parent) : Object(parent) {
    editor.textColor = {255, 255, 255, 255};
    editor.flags = 2;
}

bool AnyArgumentMatch(std::vector<std::string>& args, const char* text) {
    return std::any_of(args.begin(), args.end(), [&](const std::string& arg) {
        return arg.size() > 2 && std::strstr(text, arg.c_str());
    });
}

void ConsoleInput::UpdateHelper(ObjectUpdate& update) {
    const int count = static_cast<int>(suggestions.size());
    if (!count) { selected = -1; return; }
    int direction = 0;
    if (update.input->IsButtonPressed(static_cast<hk::Button>(40))) direction = 1;
    else if (update.input->IsButtonPressed(static_cast<hk::Button>(38))) direction = -1;
    if (direction) selected = std::clamp(selected + (drawAbove ? -direction : direction), -1, count - 1);
    if (selected >= 0 && selected < count && update.input->IsButtonPressed(static_cast<hk::Button>(13))) {
        editor.SetText(suggestions[selected]);
        selected = -1;
    }
}

void ConsoleInput::DrawHelper(ObjectUpdate& update) {
    if (editor.text.size() <= 2) {
        suggestions.clear();
        previousText.clear();
        return;
    }
    if (previousText != editor.text) {
        previousText = editor.text;
        auto lower = previousText;
        aw::AnsiLower(lower);
        std::vector<std::string> args;
        CommandContext::ParseCommand(lower.c_str(), args);
        suggestions.clear();
        for (auto* object : context->objectMgr->ordered) {
            if (!object->fullName.empty() && AnyArgumentMatch(args, object->fullName.c_str()))
                suggestions.push_back(object->fullName + " " + object->Save());
            if (suggestions.size() == 8) break;
        }
        for (const auto& cmd : context->commands->commands) {
            if (suggestions.size() == 8) break;
            if (AnyArgumentMatch(args, cmd->name.c_str())) suggestions.push_back(cmd->name + " " + cmd->usage);
        }
    }
    if (suggestions.empty()) return;
    highlight.resize(suggestions.size(), 0.f);
    const int height = update.CalcDpi(16);
    const int total = static_cast<int>(suggestions.size()) * height;
    const int start = editor.bounds.y + (drawAbove ? -total : editor.bounds.h);
    Rect box{editor.bounds.x, start, std::max(editor.bounds.w / 2, update.CalcDpi(512)), total};
    auto* list = &update.render->GetRenderList();
    gfx::CanvasBoxShadow shadow(list);
    shadow.SetColor({0, 0, 0, 127});
    shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
    shadow.DrawOutline(box);
    gfx::CanvasRoundRect panel(list);
    panel.SetRoundFactor(static_cast<float>(update.CalcDpi(2)));
    panel.SetColor({50, 52, 54, 220});
    panel.Draw(box, true);
    for (int i = 0; i < static_cast<int>(suggestions.size()); ++i) {
        auto& amount = highlight[i];
        amount = selected == i ? std::min(1.f, amount + update.deltaSeconds * 15.f)
                               : std::max(0.f, amount - update.deltaSeconds * 7.5f);
        Rect row{box.x, drawAbove ? editor.bounds.y - (i + 1) * height : start + i * height, box.w, height};
        if (amount > 0) {
            gfx::CanvasRoundRect background(list);
            background.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
            background.SetColor({70, 72, 74, static_cast<uint8_t>(amount * 220)});
            background.Draw(row, true);
        }
        gfx::CanvasText text(list, update.resources->labelFont.Get());
        text.SetColor({220, 220, 220, 255});
        text.SetText(suggestions[i].c_str());
        text.Draw(row, gfx::CanvasTextAlign::Left);
    }
}

void ConsoleInput::Update(ObjectUpdate& update) {
    auto* window = static_cast<Window*>(parent);
    auto& bounds = parent->GetRect();
    SetRect(0, bounds.h - window->CalcTakenHeight() - 28, bounds.w, 28);
    auto box = CalcRect(update);
    box.Margin(update.CalcDpi(3));
    {
        gfx::AutoScissorScope clip(update.render, gfx::Scissor(box));
        editor.bounds = box;
        editor.bounds.Margin(update.CalcDpi(4));
        editor.focused = update.objectMgr->topMost == parent;
        gfx::CanvasRoundRect panel(&update.render->GetRenderList());
        panel.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
        panel.SetColor({32, 32, 32, 100});
        panel.Draw(box, true);
        editor.font = context->resources->consoleFont;
        editor.Update(update);
    }
    drawAbove = editor.bounds.y + editor.bounds.h + update.CalcDpi(16) * static_cast<int>(suggestions.size())
                > update.render->GetScreenHeight();
    UpdateHelper(update);
    DrawHelper(update);
}
} // namespace aw::ui
