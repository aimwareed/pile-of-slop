#include "context.hpp"
#include "class.hpp"
#include "library.hpp"
#include "lua_scriptstab.hpp"
#include "lua_security.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/advancedtab.hpp"
#include "../aw-ui-x86/alias.hpp"
#include "../aw-ui-x86/concommand.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/settingstab.hpp"
#include "../aw-ui-x86/xmldocument.hpp"
#include <lua.hpp>

namespace aw::lua {
Context::Context() : ModuleBaseImpl(*GetModuleSystem()) {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto listen = [&](auto method, int priority = 0) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, method);
    };
    listen(&Context::OnInit);
    listen(&Context::OnShutdown);
    listen(&Context::OnRegisterCmds);
    listen(&Context::OnLoadScript);
    listen(&Context::OnUnloadScript);
    listen(&Context::OnIsScriptRunning);
    listen(&Context::OnFrame, -100);
    listen(&Context::OnSettingsNavTabs);
    listen(&Context::OnSettingsAdvancedTab);
    listen(&Context::OnXMLOverride);
    listen(&Context::OnConfigSave, -1);
}
Context::~Context() = default;

void Context::OnSettingsNavTabs(aw::ui::SettingsNavTabs& event) {
    auto& settings = *event.settings;
    auto tab = std::make_unique<ui::LuaScriptsTab>(settings.navigation.get());
    scriptsTab = tab.get();
    settings.tabs.push_back(std::move(tab));
}

void Context::OnSettingsAdvancedTab(aw::ui::SettingsAdvancedTab& event) {
    securityGroup = std::make_unique<ui::LuaSecurityGroup>(event.tab);
}

void Context::OnConfigSave(aw::ui::ConfigSave& event) {
    if (!scriptsTab || !scriptsTab->loadWithConfig->GetValue()) return;
    event.data += "lua.unloadall\n";
    for (const auto& entry : scriptsTab->files->GetEntries()) {
        IsScriptRunning query;
        query.name = entry.name;
        GetModuleSystem()->RunCallbacks(query);
        if (query.running) event.data += "lua.load \"" + entry.name + "\"\n";
    }
}

void Context::OnRegisterCmds(aw::ui::RegisterCommands& event) {
    auto add = [&](const char* name, const char* desc, const char* usage, aw::ui::ConCommand::Callback fn) {
        auto* cmd = event.commands->RegisterCommand(name, fn, this);
        cmd->SetDescription(desc);
        if (usage) cmd->SetUsage(usage);
    };
    add("lua.run", "Run lua script as string.", "<string>", aw::ui::CommandThunk<Context, &Context::RunCommand>);
    add("lua.load", "Load lua script from file.", "<scriptname>", aw::ui::CommandThunk<Context, &Context::LoadCommand>);
    add("lua.unload", "Unload lua script.", "<scriptname>", aw::ui::CommandThunk<Context, &Context::UnloadCommand>);
    add("lua.unloadall", "Unload all lua scripts.", nullptr, aw::ui::CommandThunk<Context, &Context::UnloadAllCommand>);
    add("lua.reset", "Reset lua state.", nullptr, aw::ui::CommandThunk<Context, &Context::ResetCommand>);
}

void Context::RunCommand(Args& args) {
    MutexLock lock(mutex);
    RunScript(aw::ui::CommandContext::ConnectArgs(args, 1), "lua.run");
}
void Context::LoadCommand(Args& args) {
    if (args.size() >= 2) RunFile(args[1]);
}
void Context::UnloadCommand(Args& args) {
    if (args.size() < 2) return;
    UnloadScript unload;
    unload.name = args[1];
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(unload);
}
void Context::UnloadAllCommand(Args&) {
    UnloadScript unload;
    unload.name = "";
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(unload);
}
void Context::ResetCommand(Args&) {
    MutexLock lock(mutex);
    ResetState();
}

void Context::OnInit(aw::CommonInit&) {
    securityGroup->LoadPermissions();
    InitState();
}
void Context::OnShutdown(aw::CommonShutdown&) { ShutdownState(); }

void Context::ResetState() {
    ShutdownState();
    InitState();
}

void Context::ShutdownState() {
    UnloadScript unload;
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(unload);
    libraries.clear();
    if (auto* objects = GetModuleMgr()->FindModule<aw::ui::ObjectMgr>()) objects->ProcessDeletionQueue();
    lua_close(state);
    state = nullptr;
}
} // namespace aw::lua
