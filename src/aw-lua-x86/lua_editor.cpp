#include "lua_editor.hpp"
#include "lua_scriptstab.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/resources.hpp"
#include <algorithm>
#include <climits>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace aw::lua::ui {
LuaEditor::LuaEditor(aw::ui::Context* parent, std::string filename, std::string contents)
    : Window(parent), luaContext(GetModuleMgr()->FindModule<aw::lua::Context>()), scriptsTab(luaContext->scriptsTab) {
    SetName(filename);
    SetIcon(parent->resources->editorIcon, 0.75f);
    SetRect(100, 100, 640, 480);
    resizable = true;
    minimumSize = {256, 256};
    AddHeaderButton(aw::ui::WindowExitButton(this, aw::ui::WindowRemoveExitCallback));
    aw::ui::WindowHeaderButton button{};
    button.width = 48;
    button.label = "Save";
    button.callback = [](Window* window) { SaveScriptCallback(static_cast<LuaEditor*>(window)); };
    AddHeaderButton(button);
    button.label = "run";
    button.callback = [](Window* window) { RunScriptCallback(static_cast<LuaEditor*>(window)); };
    AddHeaderButton(button);
    edit.flags = 1 | 2 | 32;
    edit.textColor = {255, 255, 255, 255};
    edit.SetText(contents);
    edit.onDrawChar = [](gfx::CanvasText* canvas, void* self) { StaticRenderSyntax(*canvas, static_cast<LuaEditor*>(self)); };
    edit.drawArgument = this;
    edit.onInput = [](char32_t ch, void* self) { return StaticCharTyped(ch, static_cast<LuaEditor*>(self)); };
    edit.inputArgument = this;
    SetActive(true);
    parent->objectMgr->topMost = this;
}

void LuaEditor::AddEditHistory() {
    snapshotLength = edit.text.size();
    undoDepth = 0;
    auto& saved = history.Next();
    saved.text = edit.text;
    saved.cursor = edit.cursor;
}

bool LuaEditor::OnCharTyped(char32_t ch) {
    if (ch == 26 || ch == 25) {
        if (ch == 25 && undoDepth) --undoDepth;
        if (undoDepth < history.Size()) {
            const auto& saved = history.FromNewest(undoDepth);
            edit.SetText(saved.text);
            edit.cursor = saved.cursor;
            snapshotLength = edit.text.size();
        }
        if (ch == 26) ++undoDepth;
        return true;
    }
    undoDepth = 0;
    if (ch == 18) { RunScript(); return true; }
    if (ch == 19) { SaveScript(); return true; }
    if (ch == 22) AddEditHistory();
    if (++editsSinceSnapshot > 20 || GetTickCount64() - lastEditTick > 1000) {
        AddEditHistory();
        editsSinceSnapshot = 0;
    }
    lastEditTick = GetTickCount64();
    return false;
}

void LuaEditor::RunScript() {
    luaContext->RunScript(edit.text, scriptsTab->ValidateScriptName(name));
}
void LuaEditor::SaveScript() {
    auto file = DiskFile::Open(UTF8ToUTF16(scriptsTab->ValidateScriptName(name)), DiskFile::OpenMode::Write);
    if (file) {
        file.Write(edit.text.data(), edit.text.size());
        file.Close();
        scriptsTab->BtnRefreshScripts();
    }
}
void LuaEditor::SaveScriptCallback(LuaEditor* editor) { editor->SaveScript(); }
void LuaEditor::RunScriptCallback(LuaEditor* editor) { editor->RunScript(); }
bool LuaEditor::StaticCharTyped(char32_t ch, LuaEditor* editor) { return editor->OnCharTyped(ch); }
void LuaEditor::StaticRenderSyntax(gfx::CanvasText& canvas, LuaEditor* editor) { editor->OnRenderSyntax(canvas); }

void LuaEditor::Update(aw::ui::ObjectUpdate& update) {
    auto* menu = context->objectMgr->FindObject("menu");
    if (menu && menu->GetType() == Window::typeId) {
        open = static_cast<Window*>(menu)->open;
        if (!open) edit.focused = false;
    }
    Window::Update(update);
}

void LuaEditor::UpdateWindow(aw::ui::WindowUpdate& frame) {
    Window::UpdateWindow(frame);
    auto& update = frame.update;
    aw::ui::Rect clip{frame.bounds.x, frame.bounds.y + frame.header.h,
                      update.CalcDpi(rect.w), update.CalcDpi(rect.h - 28)};
    auto content = clip;
    content.w = std::max(content.w, edit.extent.x);
    content.h = std::max(content.h, edit.extent.y);
    scroll.SetRect(clip, content);
    scroll.Update(update);
    clip.w -= update.CalcDpi(16);
    edit.bounds = {content.x + scroll.offset.x, content.y + scroll.offset.y, clip.w, content.h};
    gfx::AutoScissorScope clipScope(update.render, gfx::Scissor(clip));
    token = Token::None;
    memberNames = nullptr;
    completionNames = nullptr;
    delimiterOffset = 0;
    completions.clear();
    edit.font = context->resources->consoleFont;
    edit.Update(update);

    if (edit.cursor != previousCursor) {
        previousCursor = edit.cursor;
        if (edit.cursorPos.y != -1) {
            const int top = edit.cursorPos.y, bottom = top + edit.lineHeight;
            if (bottom > clip.y + clip.h) scroll.ScrollToPos(scroll.offset.y + clip.y + clip.h - bottom);
            else if (top < clip.y) scroll.ScrollToPos(scroll.offset.y + clip.y - top);
        }
    }
    if (!completions.empty()) {
        gfx::AutoScissorScope screen(update.render, {0, 0, update.render->GetScreenWidth(), update.render->GetScreenHeight()}, false);
        auto* list = &update.render->GetRenderList();
        gfx::CanvasText label(list, context->resources->labelFont.Get());
        gfx::CanvasRoundRect box(list);
        const int inset = update.CalcDpi(4);
        const int row = label.GetHeight() + update.CalcDpi(8);
        box.SetRoundFactor(static_cast<float>(inset));
        box.SetColor({60, 60, 60, 200});
        box.Draw({completionPos.x, completionPos.y, update.CalcDpi(128), row * static_cast<int>(completions.size())}, true);
        for (auto text : completions) {
            label.SetText(text.data());
            label.Draw(float(completionPos.x + inset), float(completionPos.y + inset), INT_MAX);
            completionPos.y += row;
        }
    }
    if (std::abs(static_cast<int>(edit.text.size() - snapshotLength)) > 20) AddEditHistory();
}
} // namespace aw::lua::ui
