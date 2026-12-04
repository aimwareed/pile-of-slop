#include "advancedtab.hpp"
#include "activebinds.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <windows.h>
#include <shellapi.h>

namespace aw::ui {
AdvancedTab::AdvancedTab(ObjectBase* parent) : Tab(parent) {
    SetName("Advanced", "adv");
    ui = std::make_unique<Groupbox>(this);
    ui->SetName("UI");
    ui->SetRect(328, 16, 296, automatic);
    scale = std::make_unique<Combobox>(ui.get());
    scale->SetName("Dpi Scale", "dpi");
    scale->SetDescription("Scale the UI size by this amount.");
    std::vector<std::string> options;
    int defaultIndex = 0;
    for (int percent = 75; percent <= 300; percent += 25) {
        auto label = std::to_string(percent) + "%";
        if (percent == context->dpi.VirtualToPhysical(100)) {
            label += " (default)";
            defaultIndex = static_cast<int>(options.size());
        }
        options.push_back(std::move(label));
    }
    scale->SetOptions(options);
    scale->SetDefaultValue(defaultIndex);
    scale->onChange = ComboboxThunk<AdvancedTab, &AdvancedTab::ApplyDpiScale>;
    scale->callbackArgument = this;
    scale->SetFlag(ObjectFlag::DisableVarHelper, true, false);
    showBinds = std::make_unique<Combobox>(ui.get());
    showBinds->SetName("Show Binds", "binds");
    showBinds->SetDescription("Show the list of current binds and their current value.");
    showBinds->SetOptions({"Off", "Vars", "Names", "Short Names"});
    confirmations = std::make_unique<Checkbox>(ui.get());
    confirmations->SetName("Show Confirmations", "confirm");
    confirmations->SetDescription("Ask for confirmation when saving settings.");
    confirmations->SetFlag(ObjectFlag::DisableVarHelper, true, false);
    confirmations->Load("On");
    confirmations->SetDefault();

    general = std::make_unique<Groupbox>(this);
    general->SetName("General");
    general->SetRect(16, 16, 296, automatic);
    menuKey = std::make_unique<Keybox>(general.get());
    menuKey->SetName("Open Menu Key", "menukey");
    menuKey->SetDescription("Bind for main menu toggle.");
    menuKey->defaultValue = menuKey->value = static_cast<hk::Button>(VK_INSERT);
    consoleKey = std::make_unique<Keybox>(general.get());
    consoleKey->SetName("Open Console Key", "conkey");
    consoleKey->SetDescription("Console for more customization.");
    folder = std::make_unique<Button>(general.get());
    folder->SetName("Open Settings Folder");
    folder->callback = ButtonThunk<AdvancedTab, &AdvancedTab::OpenSettingsFolder>;
    folder->callbackArgument = this;
    folder->SetHeight(24);
}
AdvancedTab::~AdvancedTab() = default;
bool AdvancedTab::ShowConfirmations() const { return confirmations->button.checked; }
void AdvancedTab::ApplyDpiScale() {
    DpiChanged event;
    event.dpi = static_cast<int>((25 * (scale->GetValue() + 3)) * 0.96f);
    GetModuleSystem()->RunCallbacks(event);
}
void AdvancedTab::OpenSettingsFolder() {
    auto path = DiskFile::GetRootDirectory();
    ShellExecuteW(nullptr, L"open", path, nullptr, nullptr, SW_SHOWDEFAULT);
}
void AdvancedTab::Update(ObjectUpdate& update) { Tab::Update(update); }
void AdvancedTab::UpdateBinds() {
    MutexLock guard(context->mutex);
    auto* objects = context->objectMgr;
    if (!objects) return;
    auto window = [&](const char* key) {
        auto* object = objects->FindObject(key);
        return object && object->GetType() == Window::typeId ? static_cast<Window*>(object) : nullptr;
    };
    if (auto* binds = window("bind")) {
        auto* list = binds->FindChildByShortName("list", false);
        if (list && list->GetType() == ActiveBinds::typeId) {
            static_cast<ActiveBinds*>(list)->SetNamingStyle(showBinds->GetValue());
            binds->SetActive(showBinds->GetValue() > 0);
        }
    }
    if (auto* console = window("con")) console->SetOpenKey(consoleKey->value);
    if (menuKey->value == hk::Button::Mouse1 || menuKey->value == hk::Button::None)
        menuKey->value = static_cast<hk::Button>(VK_INSERT);
    if (auto* menu = window("menu")) menu->SetOpenKey(menuKey->value);
}
} // namespace aw::ui
