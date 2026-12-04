#pragma once
#include "alias.hpp"

namespace aw::ui {
class UtilCommands : public aw::Module<UtilCommands> {
public:
    UtilCommands();
    void LoopVar(CommandContext::Arguments& args);
    void LoopVarF(CommandContext::Arguments& args);
    void OnRegisterCmds(RegisterCommands& event);
private:
    CommandContext* commands = nullptr;
    ObjectMgr* objects = nullptr;
};
} // namespace aw::ui
