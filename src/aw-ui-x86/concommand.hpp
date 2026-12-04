#pragma once
namespace aw::lua::ui { class LuaScriptsTab; }

#include <string>
#include <string_view>
#include <vector>

namespace aw::ui {
template<class T, void (T::*method)(std::vector<std::string>&)>
void CommandThunk(void* owner, std::vector<std::string>& args) {
    (static_cast<T*>(owner)->*method)(args);
}

class CommandContext;
class ConCommand {
public:
    void SetUsage(std::string_view text) { usage = text; }
    void SetDescription(std::string_view text);
    using Callback = void (*)(void*, std::vector<std::string>&);
    ConCommand(CommandContext* context, std::string_view name, Callback callback, void* argument);
private:
    friend class ConfigurationTab;
    friend class aw::lua::ui::LuaScriptsTab;
    friend class BindSystem;
    friend class AliasSystem;
    friend class ConsoleInput;
    friend class CommandContext;
    CommandContext* context;
    std::string name, description, usage;
    void* argument;
    Callback callback;
};
} // namespace aw::ui
