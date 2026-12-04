#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/usercmd.hpp"

namespace aw::csgo::lua {
class UserCmdEx : public sdk::UserCmd {
public:
    UserCmdEx(sdk::UserCmd& command, bool& send);
    ~UserCmdEx() override;
    bool sendPacket;
private:
    sdk::UserCmd& original;
    bool& originalSendPacket;
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(UserCmdEx) == 112);
#endif

class ClsUserCmd : public aw::lua::Class<ClsUserCmd, UserCmdEx, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    void GetViewAngles(UserCmdEx* cmd, aw::lua::State& state);
    void SetViewAngles(UserCmdEx* cmd, aw::lua::State& state);
    void GetSendPacket(UserCmdEx* cmd, aw::lua::State& state);
    void SetSendPacket(UserCmdEx* cmd, aw::lua::State& state);
    void GetButtons(UserCmdEx* cmd, aw::lua::State& state);
    void SetButtons(UserCmdEx* cmd, aw::lua::State& state);
    void GetForwardMove(UserCmdEx* cmd, aw::lua::State& state);
    void SetForwardMove(UserCmdEx* cmd, aw::lua::State& state);
    void GetSideMove(UserCmdEx* cmd, aw::lua::State& state);
    void SetSideMove(UserCmdEx* cmd, aw::lua::State& state);
    void GetUpMove(UserCmdEx* cmd, aw::lua::State& state);
    void SetUpMove(UserCmdEx* cmd, aw::lua::State& state);
};
}
