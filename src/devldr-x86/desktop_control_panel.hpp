#pragma once

#include "desktop_window.hpp"

#include <string>

#include "../aw-ui-x86/window.hpp"

namespace aw::ui {
class Button;
class Checkbox;
class Combobox;
class Editbox;
class Groupbox;
class Text;
}

namespace devldr {

struct LoadModuleSelection : aw::TypedObject<LoadModuleSelection, aw::CallbackVars> {
    std::string process;
    std::string module;
    int method = 0;
    bool debugMode = false;
    bool exitAfterLoad = false;
    bool mapSyscalls = false;
};

class DesktopControlPanel final : public aw::ui::Window {
public:
    explicit DesktopControlPanel(aw::ui::Context& context);
    ~DesktopControlPanel() override;

    void Update(aw::ui::ObjectUpdate& update) override;

    void RefreshModules();
    void RefreshProcesses();
    void QueueModuleLoad();

private:
    aw::ui::Groupbox* loadGroup = nullptr;
    aw::ui::Combobox* process = nullptr;
    aw::ui::Combobox* module = nullptr;
    aw::ui::Combobox* method = nullptr;
    aw::ui::Editbox* seed = nullptr;
    aw::ui::Checkbox* debugMode = nullptr;
    aw::ui::Checkbox* exitAfterLoad = nullptr;
    aw::ui::Checkbox* mapSyscalls = nullptr;
    aw::ui::Button* loadModule = nullptr;
    aw::ui::Button* loadDriver = nullptr;
    aw::ui::Text* driverStatus = nullptr;
    std::string selectedProcess;
};

} // namespace devldr
