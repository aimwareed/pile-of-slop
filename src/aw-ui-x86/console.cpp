#include "console.hpp"
#include "context.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {
Console::Console(Context* context) : Window(context) {
    SetIcon(context->resources->consoleIcon, .75f);
    SetName("Console", "con");
    SetOpenKey(static_cast<hk::Button>(112));
    SetRect(100, 100, 640, 480);
    resizable = true;
    AddHeaderButton(WindowExitButton(this, WindowCloseExitCallback));
    log = std::make_unique<ConsoleLog>(this);
    input = std::make_unique<ConsoleInput>(this);
    input->editor.onInput = [](char32_t c, void* arg) { return StaticCharTyped(c, static_cast<Console*>(arg)); };
    input->editor.inputArgument = this;
    Printf("AIMWARE Cheat Console. Type cmds for list of commands.\n");
}

void Console::Clear() {
    MutexLock lock(context->mutex);
    log->editor.text.clear();
}

void Console::Printf(std::string_view message) {
    MutexLock lock(context->mutex);
    CallbackGuiConsoleLog event;
    event.message = message;
    GetModuleSystem()->RunCallbacks(event);
    auto& text = log->editor.text;
    text.append(message);
    if (text.size() > 0x20000) text.erase(0, text.size() - 0x1f000);
    if (log->editor.selectionStart == -1 || log->editor.selectionLength <= 0) log->scroll.ScrollToBottom();
}

void Console::ExecuteCommand(const char* text, int flags) { context->commands->ExecuteCommand(text, flags); }
bool Console::StaticCharTyped(char32_t character, Console* console) { return console->OnCharTyped(character); }

bool Console::OnCharTyped(char32_t character) {
    if (character != 13 || input->selected != -1) return false;
    const auto command = input->editor.text;
    history.Next() = command;
    historyOffset = -1;
    input->editor.text.clear();
    Printf("] " + command + "\n");
    ExecuteCommand(command.c_str(), 0);
    log->scroll.ScrollToBottom();
    return true;
}

void Console::Update(ObjectUpdate& update) {
    if (update.input->IsButtonPressed(toggleButton)) update.input->ClearCharacterBuffer();
    Window::Update(update);
    if (update.input->IsButtonPressed(static_cast<hk::Button>(38)) && input->selected <= 0 && history.Size()) {
        historyOffset = (historyOffset + 1) % history.Size();
        input->editor.SetText(history.FromNewest(historyOffset));
    } else if (update.input->IsButtonPressed(static_cast<hk::Button>(40))) historyOffset = -1;
}
} // namespace aw::ui
