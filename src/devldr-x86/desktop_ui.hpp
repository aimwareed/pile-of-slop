#pragma once

#include "desktop_events.hpp"
#include "module_loader.hpp"

#include <memory>
#include <string>
#include <string_view>

#include "../aw-gfx-x86/texture.hpp"

namespace aw::ui {
class Console;
class Context;
class ObjectBase;
struct RegisterCommands;
class SettingsTab;
class Window;
}

namespace devldr {

class DesktopControlPanel;
struct LoadModuleSelection;

class DesktopUi : public DesktopCommandSink {
public:
    DesktopUi(aw::ui::Context& context, aw::gfx::ResourceRef<aw::gfx::Texture> windowIcon);
    ~DesktopUi() override;

    void DetachConsole();
    void OnRegisterCommands(aw::ui::RegisterCommands& event);
    void ApplyLoadSelection(const LoadModuleSelection& selection);
    void PollModuleFile();
    bool ExecuteDesktopCommand(const DesktopCommandEvent& event) override;
    ModuleLoader& Loader() { return loader; }

private:
    std::unique_ptr<aw::ui::Console> console;
    std::unique_ptr<aw::ui::SettingsTab> settings;
    aw::gfx::ResourceRef<aw::gfx::Texture> icon;
    std::unique_ptr<DesktopControlPanel> controlPanel;
    ModuleLoader loader;
    ModuleFileWatcher moduleWatcher;
    std::wstring watchedModule;
};

// Delivers desktop-thread output while a desktop console is attached.
void WriteDesktopConsole(std::string_view message);
void PauseConsole();
void SetUnloadModuleLabel(aw::ui::ObjectBase& button);
void SetLoadModuleLabel(aw::ui::ObjectBase& button);

} // namespace devldr
