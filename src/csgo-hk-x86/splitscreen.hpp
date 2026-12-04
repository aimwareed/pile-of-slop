#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::hk {
class SplitScreen : public Module<SplitScreen> {};
struct ReadPackets : TypedObject<ReadPackets, CallbackVars> {
    bool skip = false;
};
struct SplitScreenSetLocalPlayerIsResolvable : TypedObject<SplitScreenSetLocalPlayerIsResolvable, CallbackVars> {
    const char* context;
    int line;
    bool resolvable;
    void** callerStack;
};
}
namespace aw {
template<> csgo::hk::SplitScreen* ModuleWithFactory<csgo::hk::SplitScreen>::CreateModule();
}
