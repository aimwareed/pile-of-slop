#include "cls_stringcmd.hpp"

namespace aw::csgo::lua {
void ClsStringCmd::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "StringCmd";
    AddMethod<&ClsStringCmd::GetCmd>("Get");
    AddMethod<&ClsStringCmd::SetCmd>("Set");
}

void ClsStringCmd::GetCmd(StringCmd* command, aw::lua::State& state) { state.PushString(command->command); }
void ClsStringCmd::SetCmd(StringCmd* command, aw::lua::State& state) {
    if (state.GetArgCount() >= 2) command->command = state.GetString(2);
}
} // namespace aw::csgo::lua
