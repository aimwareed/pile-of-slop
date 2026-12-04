#include "alias.hpp"
#include "concommand.hpp"
#include "../aw-core-x86/string.hpp"

#include <algorithm>
#include <fmt/core.h>

namespace aw::ui {
Alias::Alias(std::string name, std::string command) : name(std::move(name)), command(std::move(command)) {}
Alias::Alias(Alias&&) = default;
Alias::~Alias() = default;

AliasSystem::AliasSystem() : commands(GetModuleMgr()->FindOrCreateModule<CommandContext>()) {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &AliasSystem::OnConfigSave);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &AliasSystem::OnRegisterCmds);
}
Alias* AliasSystem::Find(std::string_view name) {
    for (auto& alias : aliases) if (aw::AnsiLowerCompare(alias.name, name)) return &alias;
    return nullptr;
}

void AliasSystem::AliasClear(std::vector<std::string>& args) {
    if (args.size() == 1) aliases.clear();
    if (args.size() == 2) {
        const auto it = std::find_if(aliases.begin(), aliases.end(), [&](auto& a) { return a.name == args[1]; });
        if (it != aliases.end()) aliases.erase(it);
    }
}
void AliasSystem::AliasCommand(std::vector<std::string>& args) {
    if (args.size() == 1) {
        ConfigSave event;
        OnConfigSave(event);
        commands->Printf(event.data);
    } else if (args.size() == 2) {
        AliasClear(args);
    } else if (args.size() > 2) {
        auto it = std::find_if(aliases.begin(), aliases.end(), [&](auto& a) { return a.name == args[1]; });
        if (it == aliases.end()) aliases.push_back(Alias(args[1], args[2]));
        else it->command = args[2];
    }
}

void AliasSystem::OnConfigSave(ConfigSave& event) {
    event.data.append("unalias\n");
    for (auto& alias : aliases) event.data += fmt::format("alias {} \"{}\"\n", alias.name, alias.command);
}

void AliasSystem::OnRegisterCmds(RegisterCommands& event) {
    auto* alias = event.commands->RegisterCommand("alias", CommandThunk<AliasSystem, &AliasSystem::AliasCommand>, this);
    alias->description = "Alias command to another command.";
    alias->usage = "<name> <command>";
    auto* unalias = event.commands->RegisterCommand("unalias", CommandThunk<AliasSystem, &AliasSystem::AliasClear>, this);
    unalias->description = "Clear alias commands.";
    unalias->usage = "<name>";
}
} // namespace aw::ui
