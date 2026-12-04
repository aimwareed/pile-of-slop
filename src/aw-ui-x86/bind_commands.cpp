#include "bind.hpp"
#include "concommand.hpp"
#include "console.hpp"
#include "objectmgr.hpp"
#include "variablemgr.hpp"
#include "../aw-core-x86/format.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <algorithm>
#include <cstdlib>
#include <fmt/core.h>
#include <type_traits>

namespace aw::ui {
BindSystem::BindSystem() : ModuleBaseImpl(*GetModuleSystem()),
    input(GetModuleMgr()->FindOrCreateModule<hk::InputBase>()),
    context(GetModuleMgr()->FindOrCreateModule<Context>()),
    commandContext(GetModuleMgr()->FindOrCreateModule<CommandContext>()) {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BindSystem::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BindSystem::OnFrame);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BindSystem::OnRegisterCmds);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &BindSystem::OnConfigReset);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &BindSystem::OnConfigSave);
}
void BindSystem::OnInit(aw::CommonInit&) {}

void BindSystem::OnConfigReset(ConfigReset&) {
    for (unsigned i = 0; i < commands.size(); ++i) {
        commands[i].command.clear();
        toggles[i].slots.clear();
        toggles[i].toggled = false;
        holds[i].slots.clear();
        holds[i].down = false;
    }
    MutexLock guard(context->mutex);
    if (context->objectMgr)
        for (auto* object : context->objectMgr->ordered) object->boundButton = hk::Button::None;
}
void BindSystem::OnConfigSave(ConfigSave& event) {
    event.data += "unbindall\n";
    for (unsigned i = 0; i < commands.size(); ++i) {
        const char* key = input->GetButtonName(static_cast<hk::Button>(i));
        const auto& command = commands[i].command;
        if (!command.empty()) event.data += fmt::format("bind \"{}\" \"{}\"\n", key, command);
        auto append = [&](BindSwitchBase& binding, fmt::format_string<const char*&, std::string&, std::string&, std::string&, unsigned> format) {
            unsigned index = 0;
            for (auto& slot : binding.slots) {
                if (!slot.name.empty())
                    event.data += FormatString(format, key, slot.name, slot.values[0], slot.values[1], index++);
            }
        };
        append(toggles[i], "bindtoggle \"{}\" {} \"{}\" \"{}\" {}\n");
        append(holds[i], "bindhold \"{}\" {} \"{}\" \"{}\" {}\n");
    }
}
void BindSystem::ApplySlots(BindSwitchBase& key, bool state) {
    for (auto& slot : key.slots) {
        if (slot.name.empty()) continue;
        MutexLock guard(context->mutex);
        if (auto* object = context->objectMgr->FindObject(slot.name)) object->LoadChecked(slot.values[state]);
    }
}
void BindSystem::OnFrame(gfx::RenderFrame&) {
    for (unsigned i = 0; i < commands.size(); ++i) {
        auto key = static_cast<hk::Button>(i);
        if (input->IsButtonPressedFiltered(key)) {
            if (!commands[i].command.empty())
                if (auto* console = context->GetConsole()) console->ExecuteCommand(commands[i].command.c_str(), 0);
            toggles[i].toggled = !toggles[i].toggled;
            ApplySlots(toggles[i], toggles[i].toggled);
        }
        const bool down = input->IsButtonDownFiltered(key);
        if (holds[i].down != down) {
            holds[i].down = down;
            ApplySlots(holds[i], down);
        }
    }
}
void BindSystem::BindCommand(Args& args) {
    if (args.size() < 2) return;
    const auto key = input->GetButton(args[1].c_str());
    if (key == hk::Button::None) commandContext->Printf("\"{}\" isn't a valid key\n", args[1]);
    else commands[static_cast<unsigned>(key)].command = args.size() > 2 ? args[2] : "";
}
void BindSystem::ListBindsCommand(Args&) {
    ConfigSave event;
    OnConfigSave(event);
    commandContext->Printf(event.data);
}
void BindSystem::UnbindCommand(Args& args) {
    if (args.size() < 2) return;
    const auto key = input->GetButton(args[1].c_str());
    if (key != hk::Button::None) commands[static_cast<unsigned>(key)].command.clear();
}
void BindSystem::ClearSlots(BindSwitchBase& key) {
    for (auto& slot : key.slots)
        if (auto* object = context->objectMgr->FindObject(slot.name)) object->boundButton = hk::Button::None;
    key.slots.clear();
}
void BindSystem::UnbindHoldCommand(Args& args) {
    if (args.size() < 2) return;
    const auto key = input->GetButton(args[1].c_str());
    if (key == hk::Button::None) return;
    auto& binding = holds[static_cast<unsigned>(key)];
    ClearSlots(binding);
    binding.down = false;
}
void BindSystem::UnbindToggleCommand(Args& args) {
    if (args.size() < 2) return;
    const auto key = input->GetButton(args[1].c_str());
    if (key == hk::Button::None) return;
    auto& binding = toggles[static_cast<unsigned>(key)];
    ClearSlots(binding);
    binding.toggled = false;
}
template<class Switch>
void BindSystem::BindToggleOrHold(std::array<Switch, 256>& keys, Args& args) {
    if (args.size() < 2) return;
    const auto key = input->GetButton(args[1].c_str());
    if (key == hk::Button::None) {
        commandContext->Printf("\"{}\" isn't a valid key\n", args[1]);
        return;
    }
    auto& binding = keys[static_cast<unsigned>(key)];
    if constexpr (std::is_same_v<Switch, BindHold>) binding.down = false;
    else binding.toggled = false;
    if (args.size() == 2) {
        ClearSlots(binding);
        return;
    }
    const int index = args.size() >= 6 ? std::max(0, std::atoi(args[5].c_str())) : 0;
    auto* slot = binding.FindOrAddSlot(index);
    if (auto* object = context->objectMgr->FindObject(slot->name)) object->boundButton = hk::Button::None;
    slot->name = args[2];
    slot->values[0] = args.size() >= 4 ? args[3] : "0";
    slot->values[1] = args.size() >= 5 ? args[4] : (args.size() == 4 ? "0" : "1");
    if (auto* object = context->objectMgr->FindObject(slot->name)) object->boundButton = key;
}
void BindSystem::BindToggleCommand(Args& args) {
    BindToggleOrHold(toggles, args);
}
void BindSystem::BindHoldCommand(Args& args) {
    BindToggleOrHold(holds, args);
}
void BindSystem::ClearBindsCommand(Args&) {
    ConfigReset reset;
    OnConfigReset(reset);
}
void BindSystem::OnRegisterCmds(RegisterCommands& event) {
    auto add = [&](const char* name, const char* description, const char* usage, ConCommand::Callback callback) {
        auto* cmd = event.commands->RegisterCommand(name, callback, this);
        cmd->description = description;
        cmd->usage = usage;
    };
    add("bind", "Bind action to key.", "<key> <action>", CommandThunk<BindSystem, &BindSystem::BindCommand>);
    add("bindtoggle", "Bind toggle switch to key.", "<key> <var> <value1> <value2>", CommandThunk<BindSystem, &BindSystem::BindToggleCommand>);
    add("bindhold", "Bind hold switch to key.", "<key> <var> <value1> <value2>", CommandThunk<BindSystem, &BindSystem::BindHoldCommand>);
    add("unbind", "Unbind action from key.", "<key>", CommandThunk<BindSystem, &BindSystem::UnbindCommand>);
    add("unbindtoggle", "Unbind toggle switch from key.", "<key>", CommandThunk<BindSystem, &BindSystem::UnbindToggleCommand>);
    add("unbindhold", "Unbind hold switch from key.", "<key>", CommandThunk<BindSystem, &BindSystem::UnbindHoldCommand>);
    add("unbindall", "Clear all binds.", "", CommandThunk<BindSystem, &BindSystem::ClearBindsCommand>);
    add("binds", "List all binds.", "", CommandThunk<BindSystem, &BindSystem::ListBindsCommand>);
}
} // namespace aw::ui
