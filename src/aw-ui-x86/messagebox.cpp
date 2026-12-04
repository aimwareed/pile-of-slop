#include "messagebox.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/inputbase.hpp"

namespace aw::ui {
MessageBox::MessageBox(Context* context) : Window(context) {
    AddHeaderButton(WindowExitButton(this, WindowRemoveExitCallback));
    SetRect(0, 0, 320, 144);
    Rect area;
    if (auto* owner = context->objectMgr->topMost) {
        area = owner->GetRect();
        area.w = context->dpi.VirtualToPhysical(area.w);
        area.h = context->dpi.VirtualToPhysical(area.h);
    } else {
        auto* render = context->renderSystem->GetContext();
        area.w = render->GetScreenWidth();
        area.h = render->GetScreenHeight();
    }
    SetPos(area.x + area.w / 2 - context->dpi.VirtualToPhysical(rect.w) / 2,
           area.y + area.h / 2 - context->dpi.VirtualToPhysical(rect.h) / 2);
    open = false;
    showFooter = false;
}

void MessageBox::AddButton(std::string_view text, std::string_view command) {
    auto button = std::make_unique<Button>(this);
    button->SetName(text);
    button->SetRect(0, 0, 96, 28);
    button->callback = [](void* ptr) { OnButtonCallback(static_cast<Button*>(ptr)); };
    button->callbackArgument = button.get();
    commands[button.get()] = command;
    buttons.push_back(std::move(button));
}

void MessageBox::OnButtonCallback(Button* button) {
    auto* dialog = static_cast<MessageBox*>(button->parent);
    dialog->context->commands->ExecuteCommand(dialog->commands[button].c_str(), 0);
    dialog->Delete();
}

void MessageBox::Show() {
    int width = -16;
    for (auto* child : children) width += child->GetRect().w + 16;
    int x = (rect.w - width) / 2;
    for (auto* child : children) {
        child->SetPos(x, rect.h - 68);
        x += child->GetRect().w + 16;
    }
    open = true;
    context->objectMgr->topMost = this;
}

void MessageBox::UpdateWindow(WindowUpdate& frame) {
    Window::UpdateWindow(frame);
    auto& update = frame.update;
    const int pad = update.CalcDpi(24);
    const int offset = update.CalcDpi(rect.h - 84);
    const int inset = update.CalcDpi(1);
    Rect footer{frame.body.x + inset, frame.body.y + offset, frame.body.w - 2 * inset, frame.body.h - offset - inset};
    auto* list = &update.render->GetRenderList();
    gfx::CanvasRect fill(list, nullptr);
    fill.SetColor({0, 0, 0, 100});
    fill.DrawFilled(footer);
    gfx::CanvasText text(list, update.resources->semiboldFont.Get());
    text.SetText(description.c_str());
    text.Draw(Coord{frame.body.x + pad, frame.body.y + pad});
    if (update.input->IsButtonPressed(static_cast<hk::Button>(13)) && !buttons.empty())
        OnButtonCallback(buttons.front().get());
}
} // namespace aw::ui
