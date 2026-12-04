#pragma once
#include "weapon_events.hpp"
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::hk {
class Input : public Module<Input> {};
struct GetUserCmd : TypedObject<GetUserCmd, CallbackVars> {
    int commandNumber;
    sdk::UserCmd* command;
};
struct RunPrediction : TypedObject<RunPrediction, CallbackVars> {
    int startFrame;
    bool validFrame;
    int incomingAcknowledged, outgoingCommand;
};
struct PlayerPostThink : TypedObject<PlayerPostThink, CallbackVars> {
    sdk::BasePlayer* player;
    bool callOriginal;
};
}

namespace aw {
template<> csgo::hk::Input* ModuleWithFactory<csgo::hk::Input>::CreateModule();
}
