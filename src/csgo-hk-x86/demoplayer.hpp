#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"

namespace aw::csgo::hk {
class DemoPlayer : public Module<DemoPlayer> {};
struct GetDemoPlaybackParameters : TypedObject<GetDemoPlaybackParameters, CallbackVars> {
    sdk::DemoPlayer* player;
    sdk::DemoPlaybackParameters* parameters;
    const void* caller;
};
struct ReadPacket : TypedObject<ReadPacket, CallbackVars> {
    sdk::DemoPlayer* player;
    void* packet;
    const void* caller;
};
}

namespace aw {
template<> csgo::hk::DemoPlayer* ModuleWithFactory<csgo::hk::DemoPlayer>::CreateModule();
}
