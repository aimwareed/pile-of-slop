#include "concommand.hpp"
#include "alias.hpp"
#include "objectmgr.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <algorithm>
#include <fmt/core.h>
#include "console.hpp"
#include "context.hpp"
#include "../aw-core-x86/string.hpp"

namespace aw::ui {
ConCommand::ConCommand(CommandContext* context, std::string_view name, Callback callback, void* argument)
    : context(context), name(name), argument(argument), callback(callback) {}

CommandContext::CommandContext()
    : ModuleBaseImpl(*GetModuleSystem()), context(GetModuleMgr()->FindOrCreateModule<Context>()),
      input(GetModuleMgr()->FindOrCreateModule<hk::InputBase>()) {
    RegisterCommand("clear", CommandThunk<CommandContext, &CommandContext::Clear>, this)->description = "Clear console log.";
    RegisterCommand("keys", CommandThunk<CommandContext, &CommandContext::KeysCommand>, this)->description = "List available keys to bind.";
    RegisterCommand("vars", CommandThunk<CommandContext, &CommandContext::VarsCommand>, this)->description = "List all UI objects.";
    RegisterCommand("cmds", CommandThunk<CommandContext, &CommandContext::CmdsCommand>, this)->description = "List all commands.";
    auto* find = RegisterCommand("find", CommandThunk<CommandContext, &CommandContext::FindStrCommand>, this);
    find->description = "Find variable or command by name.";
    find->usage = "<substring>";
}

CommandContext::~CommandContext() = default;
ConCommand* CommandContext::RegisterCommand(std::string_view name, ConCommand::Callback callback, void* arg) {
    commands.push_back(std::make_unique<ConCommand>(this, name, callback, arg));
    return commands.back().get();
}

ConCommand* CommandContext::FindCommand(std::string_view name) {
    for (auto& cmd : commands) if (aw::AnsiLowerCompare(cmd->name, name)) return cmd.get();
    return nullptr;
}

const char* CommandContext::ParseCommand(const char* command, std::vector<std::string>& args) {
    args.clear();
    while (*command == ' ') ++command;
    std::string token;
    bool quoted = false;
    for (;;) {
        char c = *command;
        bool split = false;
        if (c == '"') {
            quoted = !quoted;
            c = *++command;
            if (quoted && c == '"') {
                quoted = false;
                c = *++command;
                split = true;
            }
        }
        const bool end = c == 0 || (!quoted && c == ';');
        if (c) ++command;
        if (end || split || (!quoted && c == ' ')) {
            args.push_back(token);
            token.clear();
        } else token.push_back(c);
        if (end) return command;
    }
}

void CommandContext::Printf(std::string_view message) {
    if (auto* console = context->GetConsole()) console->Printf(message);
}
std::string CommandContext::ConnectArgs(const Arguments& args, unsigned int start) {
    std::string result;
    for (size_t i = start; i < args.size(); ++i) {
        if (i != start) result += ' ';
        if (args[i].find(' ') == std::string::npos) result += args[i];
        else result += '"' + args[i] + '"';
    }
    return result;
}

void CommandContext::ExecuteCommand(const char* text, int depth) {
    if (depth > 50) {
        Printf("Command execution limit exceeded!\n");
        return;
    }
    Arguments args;
    const char* rest = ParseCommand(text, args);
    if (!args.empty() && !args[0].empty()) {
        if (auto* cmd = FindCommand(args[0])) {
            cmd->callback(cmd->argument, args);
        } else if (auto* object = context->objectMgr->FindObject(args[0])) {
            if (args.size() == 1) Printf("{} {}\n", object->GetFullName(), object->Save());
            else object->LoadChecked(ConnectArgs(args, 1));
        } else if (auto* alias = context->aliases->Find(args[0])) {
            const auto command = alias->command;
            ExecuteCommand(command.c_str(), depth + 1);
        } else Printf("Unknown command \"{}\"\n", args[0]);
    }
    if (*rest) ExecuteCommand(rest, depth + 1);
}

void CommandContext::Clear(Arguments&) {
    if (auto* console = context->GetConsole()) console->Clear();
}
void CommandContext::CmdsCommand(Arguments&) {
    for (auto& cmd : commands) Printf("{} - {}\n", cmd->name, cmd->description);
}
void CommandContext::KeysCommand(Arguments&) {
    std::vector<std::string> printed;
    for (unsigned i = 1; i < 256; ++i) {
        const char* name = input->GetButtonName(static_cast<hk::Button>(i));
        if (name && *name != '[' && std::find(printed.begin(), printed.end(), name) == printed.end()) {
            Printf("[{}] \"{}\"\n", i, name);
            printed.emplace_back(name);
        }
    }
}
void CommandContext::VarsCommand(Arguments&) {
    MutexLock lock(context->mutex);
    for (auto* object : context->objectMgr->ordered) Printf("{} {}\n", object->GetFullName(), object->Save());
}
void CommandContext::FindStrCommand(Arguments& args) {
    if (args.size() < 2) return;
    const auto& substring = args[1];
    Printf("Variables with substring \"{}\":\n", substring);
    {
        MutexLock lock(context->mutex);
        unsigned count = 0;
        for (auto* object : context->objectMgr->ordered) {
            if (!aw::AnsiLowerAnsi(object->fullName, substring)) continue;
            if (++count > 20) { Printf("More than 20 results found, shortened...\n"); break; }
            Printf("{} {}\n", object->GetFullName(), object->Save());
        }
    }
    Printf("Commands with substring \"{}\":\n", substring);
    unsigned count = 0;
    for (auto& cmd : commands) {
        if (!aw::AnsiLowerAnsi(cmd->name, substring)) continue;
        if (++count > 20) { Printf("More than 20 results found, shortened...\n"); break; }
        Printf("{} - {}\n", cmd->name, cmd->description);
    }
}
} // namespace aw::ui
