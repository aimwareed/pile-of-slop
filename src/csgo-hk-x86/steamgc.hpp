#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::sdk { enum EGCResults : int; }
namespace aw::csgo::hk {
class SteamGameCoordinator : public Module<SteamGameCoordinator> {};

struct SendGCMsg : TypedObject<SendGCMsg, CallbackVars> {
    unsigned int type;
    const void* data;
    unsigned int size;
    sdk::EGCResults result{};
    bool callOriginal = true;
};
}
namespace aw {
template<> csgo::hk::SteamGameCoordinator* ModuleWithFactory<csgo::hk::SteamGameCoordinator>::CreateModule();
}
