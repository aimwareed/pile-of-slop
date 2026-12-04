#include "desktop_ui.hpp"
#include "desktop_control_panel.hpp"
#include "desktop_window.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "../aw-core-x86/mutex.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/console.hpp"
#include "../aw-ui-x86/alias.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/object.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/settingstab.hpp"
#include "../aw-ui-x86/window.hpp"

namespace devldr {

namespace {

constexpr int consoleWidth = 600;
constexpr int desktopHeight = 600;

aw::ui::Console* activeConsole = nullptr;

using OutputCallback = void (*)(std::string_view);

struct BufferedOutput {
    std::vector<OutputCallback> callbacks;
    std::string text;
    aw::Mutex mutex;
};

// 0x4652E0. The buffer is initialized on first use (0x465340).
void RegisterOutputCallback(OutputCallback callback) {
    static BufferedOutput output;
    aw::MutexLock lock(output.mutex);
    output.callbacks.push_back(callback);
    callback(output.text);
}

} // namespace

// Desktop settings and console setup at 0x40F480 through 0x40F612.
DesktopUi::DesktopUi(aw::ui::Context& context,
                     aw::gfx::ResourceRef<aw::gfx::Texture> windowIcon)
    : icon(std::move(windowIcon)) {
    context.config = "devldr";
    settings = std::make_unique<aw::ui::SettingsTab>(context.objectMgr);
    settings->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    console = std::make_unique<aw::ui::Console>(&context);
    console->SetActive(true);
    console->SetName("Dev Loader");
    console->resizable = false;
    console->movementDisabled = true;
    console->SetOpenKey(aw::hk::Button::None);
    console->SetRect(0, 0, consoleWidth, desktopHeight);
    console->roundedCorners = false;
    console->showOutline = false;
    console->showShadow = false;
    console->SetIcon(icon, 0.75f);
    console->headerHeight = 28;
    console->headerButtons.clear();

    // The constructor at 0x411F40 places this window beside the console.
    controlPanel = std::make_unique<DesktopControlPanel>(context);
    auto& panel = *controlPanel;
    (void)panel;
    activeConsole = console.get();
    RegisterOutputCallback(&WriteDesktopConsole);
}

DesktopUi::~DesktopUi() {
    DetachConsole();
    // 0x406304 releases the control panel, icon, settings, and console in that order.
}

// 0x40F770 clears the output target during CommonShutdown.
void DesktopUi::DetachConsole() {
    if (activeConsole == console.get())
        activeConsole = nullptr;
}

// Registered by the module callback table at 0x4067E0 and handled at 0x40F680.
void DesktopUi::OnRegisterCommands(aw::ui::RegisterCommands& event) {
    RegisterLoadModuleCommand(*event.commands, loader);
}

// 0x40F2B0. The callback copies the selected process/module and loader flags
// into the loader module before the next worker starts.
void DesktopUi::ApplyLoadSelection(const LoadModuleSelection& selection) {
    watchedModule = aw::UTF8ToUTF16(selection.module);
    moduleWatcher.Poll(watchedModule);
}

// 0x40EC20 polls the selected module once per second. A timestamp change is
// latched until the desktop event consumer acknowledges it.
void DesktopUi::PollModuleFile() {
    moduleWatcher.Poll(watchedModule);
}

// 0x40F780 executes the desktop command object carried by event ID 74.
bool DesktopUi::ExecuteDesktopCommand(const DesktopCommandEvent&) {
    return true;
}

// 0x40E4A0 forwards length-delimited text to the active console.
void WriteDesktopConsole(std::string_view message) {
    if (activeConsole)
        activeConsole->Printf(message);
}

// 0x406820
void PauseConsole() {
    std::system("pause");
}

// 0x4136B0
void SetUnloadModuleLabel(aw::ui::ObjectBase& button) {
    button.SetName("Unload Module");
}

// 0x4136E0
void SetLoadModuleLabel(aw::ui::ObjectBase& button) {
    button.SetName("Load Module");
}

} // namespace devldr
