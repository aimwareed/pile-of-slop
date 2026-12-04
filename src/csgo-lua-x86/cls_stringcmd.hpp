#pragma once
#include "../aw-lua-x86/class.hpp"

namespace aw::csgo::lua {
struct StringCmd {
    std::string command;
};
class ClsStringCmd : public aw::lua::Class<ClsStringCmd, StringCmd, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    void GetCmd(StringCmd* command, aw::lua::State& state);
    void SetCmd(StringCmd* command, aw::lua::State& state);
};
} // namespace aw::csgo::lua
