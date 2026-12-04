#include "console.hpp"
#include "context.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

#include <algorithm>

namespace aw::ui {
ConsoleLog::ConsoleLog(ObjectBase* parent) : Object(parent) {
    editor.textColor = {255, 255, 255, 255};
    editor.flags = 27;
}

void ConsoleLog::Update(ObjectUpdate& update) {
    auto* window = static_cast<Window*>(parent);
    const auto& bounds = window->GetRect();
    SetRect(0, 0, bounds.w, bounds.h - window->CalcTakenHeight() - 28);
    Rect viewport = CalcRect(update);
    Rect content{viewport.x, viewport.y, std::max(editor.extent.x, viewport.w), std::max(editor.extent.y, viewport.h)};
    scroll.SetRect(viewport, content);
    scroll.Update(update);
    content.x += scroll.offset.x;
    content.y += scroll.offset.y;
    viewport.w -= update.CalcDpi(16);
    content.w = viewport.w;
    editor.bounds = content;
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(viewport));
    editor.font = context->resources->consoleFont;
    editor.Update(update);
    if (previousCursor != editor.cursor) {
        previousCursor = editor.cursor;
        const int y = editor.cursorPos.y;
        if (y == -1) return;
        const int bottom = viewport.y + viewport.h;
        if (y + editor.lineHeight > bottom) scroll.ScrollToPos(scroll.offset.y + bottom - y - editor.lineHeight);
        else if (y < viewport.y) scroll.ScrollToPos(scroll.offset.y + viewport.y - y);
    }
}
} // namespace aw::ui
