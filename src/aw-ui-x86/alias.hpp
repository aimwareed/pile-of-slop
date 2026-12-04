#pragma once
#include "context.hpp"
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::ui {
struct ConfigSave : aw::TypedObject<ConfigSave, aw::CallbackVars> {
    std::string data;
    bool settings = false;
};
struct RegisterCommands : aw::TypedObject<RegisterCommands, aw::CallbackVars> {
    CommandContext* commands;
};
struct Alias {
    Alias(std::string name, std::string command);
    Alias(Alias&&);
    Alias& operator=(Alias&&) = default;
    ~Alias();
    std::string name, command;
};

class AliasSystem : public aw::Module<AliasSystem> {
public:
    AliasSystem();
    Alias* Find(std::string_view name);
    void OnConfigSave(ConfigSave& event);
    void OnRegisterCmds(RegisterCommands& event);
protected:
    void AliasClear(std::vector<std::string>& args);
    void AliasCommand(std::vector<std::string>& args);
private:
    std::vector<Alias> aliases;
    CommandContext* commands;
};
} // namespace aw::ui
