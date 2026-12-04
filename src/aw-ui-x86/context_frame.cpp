#include "context.hpp"
#include "advancedtab.hpp"
#include "convar.hpp"
#include "console.hpp"
#include "concommand.hpp"
#include "bind.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "utilcmds.hpp"
#include "variablemgr.hpp"
#include "xmlobject.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <algorithm>

namespace aw::ui {
Context::Context() : ModuleBaseImpl(*GetModuleSystem()),
    objectMgr(GetModuleMgr()->FindOrCreateModule<ObjectMgr>()),
    variables(GetModuleMgr()->FindOrCreateModule<VariableMgr>()),
    commands(GetModuleMgr()->FindOrCreateModule<CommandContext>()),
    utilCommands(GetModuleMgr()->FindOrCreateModule<UtilCommands>()),
    binds(GetModuleMgr()->FindOrCreateModule<BindSystem>()),
    aliases(GetModuleMgr()->FindOrCreateModule<AliasSystem>()),
    input(GetModuleMgr()->FindOrCreateModule<hk::InputBase>()),
    renderSystem(GetModuleMgr()->FindOrCreateModule<gfx::RenderSystem>()),
    resources(GetModuleMgr()->FindOrCreateModule<Resources>()),
    advancedTab(nullptr), console(nullptr), lastElapsedSeconds(0), preventInput(false),
    config("default"), loadConfig(false), state105(0) {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, -100, CallbackFlags::Default, &Context::OnInit);
    system->RegisterCallback(this, 1000000, CallbackFlags::Default, &Context::OnPostInit);
    system->RegisterCallback(this, 1000, CallbackFlags::Default, &Context::OnFrame);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &Context::OnDpiChanged);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Context::OnRegisterCmds);
}
Context::~Context() = default;

void Context::OnInit(aw::CommonInit&) {
    objectMgr->context = this;
    RegisterCommands event;
    event.commands = commands;
    GetModuleSystem()->RunCallbacks(event);
    timer.Start(PerfTimer::GetCounter());
}
void Context::OnPostInit(aw::CommonInit&) {
    objectMgr->RegisterObject(objectMgr, true);
    ConVar::LinkList(this);
    auto* adv = objectMgr->FindObject("adv");
    advancedTab = adv && adv->GetType() == Tab::typeId ? static_cast<AdvancedTab*>(adv) : nullptr;
    auto* con = objectMgr->FindObject("con");
    console = con && con->GetType() == Window::typeId ? static_cast<Console*>(con) : nullptr;
    loadConfig = true;
}
void Context::OnFrame(gfx::RenderFrame& frame) {
    {
        MutexLock guard(mutex);
        if (loadConfig) {
            loadConfig = false;
            variables->LoadConfig(config);
        }
        ObjectUpdate update{};
        update.context = this;
        update.objectMgr = objectMgr;
        update.dpi = &dpi;
        auto* theme = objectMgr->FindObject("theme");
        if (theme && theme->GetType() == Tab::typeId) update.theme = static_cast<ThemeTab*>(theme);
        update.input = input;
        input->GetMousePos(&update.cursor.x, &update.cursor.y);
        update.originalCursor = update.cursor;
        update.render = frame.context;
        update.renderResources = renderSystem->GetResources();
        update.resources = resources;
        update.elapsedSeconds = static_cast<float>(timer.GetElapsedSeconds());
        update.deltaSeconds = std::clamp(update.elapsedSeconds - lastElapsedSeconds, 0.0001f, 0.2f);
        lastElapsedSeconds = update.elapsedSeconds;
        update.state74 = 1;
        objectMgr->Update(update);
        preventInput = update.state73 != 0;
        if (advancedTab) advancedTab->UpdateBinds();
    }
    input->m_keepCharBuffer = IsActive();
}
bool Context::ShouldPreventGameInput() {
    const bool active = IsActive();
    if (state105) {
        if (active) return false;
        state105 = 0;
    }
    return active;
}

namespace {
void printNames(Console* console, std::vector<std::string>& names) {
    std::sort(names.begin(), names.end());
    for (const auto& name : names) console->Printf(name + "\n");
}
}
void Context::GuiAttributesCommand(CommandContext::Arguments&) {
    if (!console) return;
    std::vector<std::string> names;
    for (const auto& entry : XMLObject::AttribList()) names.push_back(entry.first);
    names.insert(names.end(), {"update (Custom)", "load (Custom)", "save (Custom)"});
    printNames(console, names);
}
void Context::GuiElementsCommand(CommandContext::Arguments&) {
    if (!console) return;
    std::vector<std::string> names;
    for (const auto& entry : XMLObject::ObjectList()) names.push_back(entry.first);
    names.emplace_back("Custom");
    printNames(console, names);
}
void Context::OnRegisterCmds(RegisterCommands& event) {
    event.commands->RegisterCommand("gui.elements", CommandThunk<Context, &Context::GuiElementsCommand>, this)
        ->SetDescription("List available elements for UI.");
    event.commands->RegisterCommand("gui.attributes", CommandThunk<Context, &Context::GuiAttributesCommand>, this)
        ->SetDescription("List available attributes for UI.");
}
} // namespace aw::ui
