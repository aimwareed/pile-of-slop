#include "lua_scriptstab.hpp"
#include "lua_editor.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-ui-x86/advancedtab.hpp"
#include "../aw-ui-x86/concommand.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/messagebox.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-core-x86/string.hpp"

namespace aw::lua::ui {
extern const std::string ScriptExtension{".lua"};
extern const std::wstring ScriptExtensionW{L".lua"};

std::string LuaScriptsTab::ValidateScriptName(std::string name) {
    const auto dot = name.rfind('.');
    if (dot != name.npos && name.compare(dot, ScriptExtension.size(), ScriptExtension) == 0)
        return name;
    return name + ScriptExtension;
}
void LuaScriptsTab::BtnRefreshScripts() {
    std::vector<DiskFilePath> paths;
    DiskFile::Enumerate(paths, {});
    files->Clear();
    for (auto& path : paths) {
        const auto& name = path.Get();
        const auto dot = name.rfind(L'.');
        if (dot != name.npos && name.compare(dot, ScriptExtensionW.size(), ScriptExtensionW) == 0)
            files->AddEntry(UTF16ToUTF8(path), {});
    }
    files->Refresh();
}

namespace {
bool isFile(std::string_view name) { return !name.empty() && name.back() != '/'; }

void unloadScript(std::string_view name) {
    UnloadScript event;
    event.name = name;
    GetModuleSystem()->RunCallbacks(event);
}
}

LuaScriptsTab::LuaScriptsTab(ObjectBase* parent) : Tab(parent) {
    SetName("Lua Scripts", "lua");
    auto group = [&](const char* title, int x, int y, int h) {
        auto box = std::make_unique<aw::ui::Groupbox>(this);
        box->SetName(title);
        box->SetRect(x, y, 296, h);
        return box;
    };
    auto button = [&](aw::ui::Groupbox* owner, const char* title, int x, int y, void (*action)(void*)) {
        auto item = std::make_unique<aw::ui::Button>(owner);
        item->SetRect(x, y, 124, 26);
        item->SetName(title);
        item->SetCallback(action, this);
        return item;
    };
    browserGroup = group("Browse", 16, 16, parent->GetRect().h - 32);
    files = std::make_unique<aw::ui::FileBrowser>(browserGroup.get());
    files->SetRect(0, 0, 264, browserGroup->GetRect().h - 64);
    files->marked = LuaFileBrowserHighlight;
    BtnRefreshScripts();

    fileGroup = group("File", 328, 16, automatic);
    filename = std::make_unique<aw::ui::Editbox>(fileGroup.get());
    filename->SetRect(0, 0, 264, automatic);
    filename->SetName("Name");
    filename->SetDescription("Create or rename script");
    create = button(fileGroup.get(), "Create", 0, 64, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnCreateScript>);
    rename = button(fileGroup.get(), "Rename", 140, 64, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnRenameScript>);
    scriptGroup = group("Script", 328, automatic, automatic);
    unload = button(scriptGroup.get(), "Unload", 140, 0, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnUnloadScript>);
    load = button(scriptGroup.get(), "Load", 0, 0, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnLoadScript>);
    loadWithConfig = std::make_unique<aw::ui::Checkbox>(scriptGroup.get());
    loadWithConfig->SetPos(0, automatic);
    loadWithConfig->SetName("Load With Configurations", "savecfg");
    loadWithConfig->SetFlag(aw::ui::ObjectFlag::DisableVarHelper, true, false);
    edit = button(scriptGroup.get(), "Edit", 0, 78, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnEditScript>);
    remove = button(scriptGroup.get(), "Delete", 140, 78, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnDeleteScript>);
    otherGroup = group("Other", 328, automatic, automatic);
    reset = button(otherGroup.get(), "Reset Lua State", 140, 0, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnResetLuaState>);
    autorun = button(otherGroup.get(), "Set As Autorun", 0, 0, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnAutorunScript>);
    refresh = button(otherGroup.get(), "Refresh List", 0, 42, aw::ui::ButtonThunk<LuaScriptsTab, &LuaScriptsTab::BtnRefreshScripts>);

    auto* cmd = context->commands->RegisterCommand("lua.delete", aw::ui::CommandThunk<LuaScriptsTab, &LuaScriptsTab::CmdScriptDelete>, this);
    cmd->description = "Delete lua file.";
    cmd->usage = "<scriptname>";
}

LuaScriptsTab::~LuaScriptsTab() = default;
void LuaScriptsTab::Update(aw::ui::ObjectUpdate& update) { Tab::Update(update); }

std::string LuaScriptsTab::GetCurrentEntry() { return files->GetEntry(files->selected); }

aw::lua::Context* LuaScriptsTab::GetLuaContext() {
    if (!luaContext) luaContext = GetModuleMgr()->FindModule<aw::lua::Context>();
    return luaContext;
}

bool LuaFileBrowserHighlight(aw::ui::FileBrowser* browser, unsigned int index) {
    const auto entry = browser->GetEntry(index);
    IsScriptRunning event;
    event.name = entry;
    GetModuleSystem()->RunCallbacks(event);
    return event.running;
}

void LuaScriptsTab::BtnCreateScript() {
    if (!filename->editor.text.empty())
        new LuaEditor(context, ValidateScriptName(filename->editor.text), {});
}

void LuaScriptsTab::BtnEditScript() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry)) return;
    auto file = DiskFile::Open(UTF8ToUTF16(entry), DiskFile::OpenMode::Read);
    if (file) new LuaEditor(context, entry, file.ReadAsString());
}

void LuaScriptsTab::BtnRenameScript() {
    const auto entry = GetCurrentEntry();
    auto dest = filename->editor.text;
    if (entry.empty() || dest.empty()) return;
    if (isFile(entry)) dest = ValidateScriptName(std::move(dest));
    DiskFile::Rename(UTF8ToUTF16(entry), UTF8ToUTF16(dest));
    BtnRefreshScripts();
}

void LuaScriptsTab::DeleteScript(const std::string& name) {
    unloadScript(name);
    DiskFile::Delete(UTF8ToUTF16(name));
    BtnRefreshScripts();
}

void LuaScriptsTab::BtnDeleteScript() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry)) return;
    aw::ui::AdvancedTab* advanced = nullptr;
    for (auto* sibling : parent->GetChildren()) {
        if (sibling->GetShortName() == "adv") {
            advanced = static_cast<aw::ui::AdvancedTab*>(sibling);
            break;
        }
    }
    if (!advanced || advanced->ShowConfirmations()) {
        auto* dialog = new aw::ui::MessageBox(context);
        dialog->SetName("Delete script");
        dialog->SetDescription("Do you want to delete " + entry + "?");
        dialog->AddButton("Yes", "lua.delete \"" + entry + "\"");
        dialog->AddButton("No", "");
        dialog->Show();
    } else {
        DeleteScript(entry);
    }
}

void LuaScriptsTab::CmdScriptDelete(std::vector<std::string>& args) {
    if (args.size() >= 2) DeleteScript(ValidateScriptName(args[1]));
}

void LuaScriptsTab::BtnLoadScript() {
    const auto entry = GetCurrentEntry();
    if (isFile(entry)) GetLuaContext()->RunFile(entry);
}

void LuaScriptsTab::BtnUnloadScript() {
    const auto entry = GetCurrentEntry();
    if (isFile(entry)) unloadScript(entry);
}

void LuaScriptsTab::BtnResetLuaState() { GetLuaContext()->ResetState(); }

void LuaScriptsTab::BtnAutorunScript() {
    const auto entry = GetCurrentEntry();
    if (!isFile(entry) || AnsiLowerCompare(entry, "autorun.lua")) return;
    auto line = "LoadScript('" + entry + "');\n";
    {
        auto file = DiskFile::Open(L"autorun.lua", DiskFile::OpenMode::Read);
        if (file && file.ReadAsString().find(line) != std::string::npos) return;
    }
    auto file = DiskFile::Open(L"autorun.lua", DiskFile::OpenMode::ReadWrite);
    if (file) {
        file.Write(line.data(), static_cast<int>(line.size()));
        BtnRefreshScripts();
    }
}
} // namespace aw::lua::ui
