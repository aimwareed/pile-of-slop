#pragma once

#include "../aw-core-x86/modulesystem.hpp"
#include <cstdint>

namespace aw::csgo::hk {
class SteamSocketMgr : public Module<SteamSocketMgr> {};

struct NetSendTo : TypedObject<NetSendTo, CallbackVars> {
    // Both callbacks forward five x86 stack words without interpreting them.
    std::uint32_t arguments[5];
    int result;
    bool callOriginal;
};

struct NetRecvFrom : TypedObject<NetRecvFrom, CallbackVars> {
    std::uint32_t arguments[5];
    int result;
    bool callOriginal;
};
}

namespace aw {
template<> csgo::hk::SteamSocketMgr* ModuleWithFactory<csgo::hk::SteamSocketMgr>::CreateModule();
}
