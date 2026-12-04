#include "configurationtab.hpp"
#include "advancedtab.hpp"
#include "concommand.hpp"
#include "messagebox.hpp"
#include "variablemgr.hpp"
#include "../aw-core-x86/clipboard.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-core-x86/string.hpp"
#include <fmt/core.h>

namespace aw::ui {
extern const std::string ConfigExtension{".cfg"};
extern const std::wstring ConfigExtensionW{L".cfg"};

namespace {
bool isFile(std::string_view name) { return !name.empty() && name.back() != '/'; }
}

ConfigurationTab::ConfigurationTab(ObjectBase* parent) : Tab(parent) {
    SetName("Configurations", "cfg");
    auto group = [&](const char* title, int x, int y, int height) {
        auto box = std::make_unique<Groupbox>(this);
        box->SetName(title);
        box->SetRect(x, y, 296, height);
        return box;
    };
    auto button = [&](Groupbox* owner, const char* title, int x, int y, int w, void (*action)(void*)) {
        auto control = std::make_unique<Button>(owner);
        control->SetRect(x, y, w, 26);
        control->SetName(title);
        control->callback = action;
        control->callbackArgument = this;
        return control;
    };
    browse = group("Browse", 16, 16, parent->GetRect().h - 32);
    files = std::make_unique<FileBrowser>(browse.get());
    files->SetRect(0, 0, 264, browse->GetRect().h - 64);
    BtnRefreshSettings();
    file = group("File", 328, 16, automatic);
    filename = std::make_unique<Editbox>(file.get());
    filename->SetRect(0, 0, 264, automatic);
    filename->SetName("Name");
    filename->SetDescription("Create or rename configuration");
    create = button(file.get(), "Create", 0, 64, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnNewSettings>);
    rename = button(file.get(), "Rename", 140, 64, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnRenameSettings>);
    configuration = group("Configuration", 328, automatic, automatic);
    load = button(configuration.get(), "Load", 0, 0, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnLoadSettings>);
    save = button(configuration.get(), "Save", 140, 0, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnSaveSettings>);
    reset = button(configuration.get(), "Reset", 0, 42, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnResetSettings>);
    remove = button(configuration.get(), "Delete", 140, 42, 124, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnDeleteSettings>);
    other = group("Other", 328, automatic, automatic);
    importText = button(other.get(), "Import From Clipboard", 116, 0, 148, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnClipboardImport>);
    exportText = button(other.get(), "Export To Clipboard", 116, 42, 148, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnClipboardExport>);
    setDefault = button(other.get(), "Set As Default", 0, 0, 100, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnDefaultSettings>);
    refresh = button(other.get(), "Refresh List", 0, 42, 100, ButtonThunk<ConfigurationTab, &ConfigurationTab::BtnRefreshSettings>);

    auto command = [&](const char* key, const char* description, ConCommand::Callback action) {
        auto* cmd = context->commands->RegisterCommand(key, action, this);
        cmd->description = description;
        cmd->usage = "<configname>";
    };
    command("cfg.load", "Load configuration from file.", CommandThunk<ConfigurationTab, &ConfigurationTab::CmdCfgLoad>);
    command("cfg.save", "Save configuration to file.", CommandThunk<ConfigurationTab, &ConfigurationTab::CmdCfgSave>);
    command("cfg.reset", "Reset configuration file.", CommandThunk<ConfigurationTab, &ConfigurationTab::CmdCfgReset>);
    command("cfg.delete", "Delete configuration file.", CommandThunk<ConfigurationTab, &ConfigurationTab::CmdCfgDelete>);
}
ConfigurationTab::~ConfigurationTab() = default;
AdvancedTab* ConfigurationTab::GetAdvancedTab() {
    for (auto* child : parent->children)
        if (child->shortName == "adv") return static_cast<AdvancedTab*>(child);
    return nullptr;
}
std::string ConfigurationTab::GetCurrentEntry() { return files->GetEntry(files->selected); }

std::string ConfigurationTab::ValidateConfigName(std::string name) {
    auto dot = name.rfind('.');
    if (dot != name.npos && name.compare(dot, ConfigExtension.size(), ConfigExtension) == 0)
        return name;
    return name + ConfigExtension;
}
void ConfigurationTab::BtnRefreshSettings() {
    std::vector<DiskFilePath> paths;
    DiskFile::Enumerate(paths, {});
    files->Clear();
    for (auto& path : paths) {
        const auto& name = path.Get();
        auto dot = name.rfind(L'.');
        if (dot != name.npos && name.compare(dot, ConfigExtensionW.size(), ConfigExtensionW) == 0)
            files->AddEntry(UTF16ToUTF8(path), {});
    }
    files->Refresh();
}
void ConfigurationTab::BtnNewSettings() {
    if (filename->editor.text.empty()) return;
    context->variables->SaveConfig(ValidateConfigName(filename->editor.text));
    BtnRefreshSettings();
}
void ConfigurationTab::BtnRenameSettings() {
    auto entry = GetCurrentEntry();
    auto destination = filename->editor.text;
    if (destination.empty() || entry.empty()) return;
    if (isFile(entry)) destination = ValidateConfigName(std::move(destination));
    DiskFile::Rename(UTF8ToUTF16(entry), UTF8ToUTF16(destination));
    BtnRefreshSettings();
}
void ConfigurationTab::BtnLoadSettings() {
    const auto entry = GetCurrentEntry();
    if (!entry.empty()) context->variables->LoadConfig(entry);
}
void ConfigurationTab::BtnDefaultSettings() {
    const auto entry = GetCurrentEntry();
    if (isFile(entry)) context->variables->WriteConfigData("default", fmt::format("cfg.load \"{}\"", entry));
}
void ConfigurationTab::BtnClipboardExport() { nt::CopyToClipboard(context->variables->Save(false)); }
void ConfigurationTab::BtnClipboardImport() {
    std::string text;
    if (nt::CopyFromClipboard(text)) context->variables->Load(text, false);
}

void ConfigurationTab::Confirm(std::string_view title, std::string message, std::string command) {
    auto* dialog = new MessageBox(context);
    dialog->SetName(title);
    dialog->SetDescription(message);
    dialog->AddButton("Yes", command);
    dialog->AddButton("No", "");
    dialog->Show();
}
void ConfigurationTab::BtnDeleteSettings() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry)) return;
    if (GetAdvancedTab()->ShowConfirmations()) {
        Confirm("Delete configuration", fmt::format("Do you want to delete {}?", entry), fmt::format("cfg.delete \"{}\"", entry));
    } else {
        DiskFile::Delete(UTF8ToUTF16(entry));
        BtnRefreshSettings();
    }
}
void ConfigurationTab::BtnResetSettings() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry)) context->variables->Reset();
    else if (GetAdvancedTab()->ShowConfirmations())
        Confirm("Reset configuration", fmt::format("Do you want to reset {}?", entry), fmt::format("cfg.reset \"{}\"", entry));
    else context->variables->ResetConfig(entry);
}
void ConfigurationTab::BtnSaveSettings() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry)) return;
    if (!GetAdvancedTab()->ShowConfirmations() || context->variables->currentConfig == entry) context->variables->SaveConfig(entry);
    else Confirm("Save configuration", fmt::format("Do you want to override {}?", entry), fmt::format("cfg.save \"{}\"", entry));
}

void ConfigurationTab::CmdCfgDelete(Args& args) {
    if (args.size() < 2) return;
    const auto name = ValidateConfigName(args[1]);
    if (!name.empty()) {
        DiskFile::Delete(UTF8ToUTF16(name));
        BtnRefreshSettings();
    }
}
void ConfigurationTab::CmdCfgLoad(Args& args) {
    if (args.size() >= 2) context->variables->LoadConfig(ValidateConfigName(args[1]));
}
void ConfigurationTab::CmdCfgReset(Args& args) {
    if (args.size() < 2) return;
    const auto name = ValidateConfigName(args[1]);
    if (name.empty()) context->variables->Reset();
    else context->variables->ResetConfig(name);
}
void ConfigurationTab::CmdCfgSave(Args& args) {
    if (args.size() < 2) return;
    context->variables->SaveConfig(ValidateConfigName(args[1]));
    BtnRefreshSettings();
}
} // namespace aw::ui
