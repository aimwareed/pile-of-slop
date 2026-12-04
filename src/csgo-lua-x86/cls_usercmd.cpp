#include "cls_usercmd.hpp"
#include "../aw-lua-x86/cls_eulerangles.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"

namespace aw::csgo::lua {
using aw::lua::ClsEulerAngles;
using aw::lua::ClsVector3;
using aw::lua::State;
using sdk::UserCmd;

UserCmdEx::UserCmdEx(UserCmd& command, bool& send)
    : UserCmd(command), sendPacket(send), original(command), originalSendPacket(send) {}

UserCmdEx::~UserCmdEx() {
    original = *this;
    originalSendPacket = sendPacket;
}

void ClsUserCmd::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "UserCmd";
    AddProperty<&UserCmd::commandNumber>("command_number");
    AddProperty<&UserCmd::tickCount>("tick_count");
    AddObjectProperty<ClsEulerAngles, &UserCmd::viewAngles>("viewangles");
    AddObjectProperty<ClsVector3, &UserCmd::aimDirection>("aimdirection");
    AddProperty<&UserCmd::forwardMove>("forwardmove");
    AddProperty<&UserCmd::sideMove>("sidemove");
    AddProperty<&UserCmd::upMove>("upmove");
    AddProperty<&UserCmd::buttons>("buttons");
    AddProperty<&UserCmd::impulse>("impulse");
    AddProperty<&UserCmd::weaponSelect>("weaponselect");
    AddProperty<&UserCmd::weaponSubtype>("weaponsubtype");
    AddProperty<&UserCmd::randomSeed>("random_seed");
    AddProperty<&UserCmd::mouseDx>("mousedx");
    AddProperty<&UserCmd::mouseDy>("mousedy");
    AddProperty<&UserCmd::hasBeenPredicted>("hasbeenpredicted");
    AddProperty<&UserCmdEx::sendPacket>("sendpacket");
    AddMethod<&ClsUserCmd::GetViewAngles>("GetViewAngles");
    AddMethod<&ClsUserCmd::SetViewAngles>("SetViewAngles");
    AddMethod<&ClsUserCmd::GetSendPacket>("GetSendPacket");
    AddMethod<&ClsUserCmd::SetSendPacket>("SetSendPacket");
    AddMethod<&ClsUserCmd::GetButtons>("GetButtons");
    AddMethod<&ClsUserCmd::SetButtons>("SetButtons");
    AddMethod<&ClsUserCmd::SetForwardMove>("SetForwardMove");
    AddMethod<&ClsUserCmd::GetForwardMove>("GetForwardMove");
    AddMethod<&ClsUserCmd::SetSideMove>("SetSideMove");
    AddMethod<&ClsUserCmd::GetSideMove>("GetSideMove");
    AddMethod<&ClsUserCmd::SetUpMove>("SetUpMove");
    AddMethod<&ClsUserCmd::GetUpMove>("GetUpMove");
}

void ClsUserCmd::GetViewAngles(UserCmdEx* cmd, State& state) {
    ClsEulerAngles::Push(state, cmd->viewAngles);
}
void ClsUserCmd::SetViewAngles(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2)
        cmd->viewAngles = *ClsEulerAngles::GetInstance()->Get(state.L(), state.GetRetCount() + 2);
}
void ClsUserCmd::GetSendPacket(UserCmdEx* cmd, State& state) { state.PushBoolean(cmd->sendPacket); }
void ClsUserCmd::SetSendPacket(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2) cmd->sendPacket = state.GetBoolean(2);
}
void ClsUserCmd::GetButtons(UserCmdEx* cmd, State& state) { state.PushInteger(cmd->buttons); }
void ClsUserCmd::SetButtons(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2) cmd->buttons = static_cast<short>(state.GetInteger(2));
}
void ClsUserCmd::GetForwardMove(UserCmdEx* cmd, State& state) { state.PushNumber(cmd->forwardMove); }
void ClsUserCmd::SetForwardMove(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2) cmd->forwardMove = static_cast<float>(state.GetNumber(2));
}
void ClsUserCmd::GetSideMove(UserCmdEx* cmd, State& state) { state.PushNumber(cmd->sideMove); }
void ClsUserCmd::SetSideMove(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2) cmd->sideMove = static_cast<float>(state.GetNumber(2));
}
void ClsUserCmd::GetUpMove(UserCmdEx* cmd, State& state) { state.PushNumber(cmd->upMove); }
void ClsUserCmd::SetUpMove(UserCmdEx* cmd, State& state) {
    if (state.GetArgCount() >= 2) cmd->upMove = static_cast<float>(state.GetNumber(2));
}
}
