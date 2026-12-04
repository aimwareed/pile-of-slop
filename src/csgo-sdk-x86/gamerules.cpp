#include "gamerules.hpp"
#include "classhelper.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include <cstring>

namespace aw::csgo::sdk {

unsigned int __init_s_gameRulesPtr() {
    const auto& client = GetCachedModuleInfo(0xc9f4e76b);
    const auto match = FindPattern(client.textStart, client.textSize, 0xb43c94cb, 0x0fc3c3c3, true);

    // The matching instruction encodes the address of the game-rules pointer.
    unsigned int slot;
    std::memcpy(&slot, reinterpret_cast<const void*>(match + 2), sizeof(slot));
    return slot;
}

RecvTable* CSGameRules::__init_DT_CSGameRulesProxy() { return GetRecvTableInternal(0x357eb123); }
RecvTable* CSGameRules::__table_DT_CSGameRulesProxy = __init_DT_CSGameRulesProxy();
int CSGameRules::__init_GetGamePhase() { return GetRecvPropOffset(__table_DT_CSGameRulesProxy, 0xb1725613); }
int CSGameRules::__prop_GetGamePhase = __init_GetGamePhase();
int CSGameRules::__init_IsFreezePeriod() { return GetRecvPropOffset(__table_DT_CSGameRulesProxy, 0xe7fbf6b9); }
int CSGameRules::__prop_IsFreezePeriod = __init_IsFreezePeriod();
int CSGameRules::__init_IsValveDS() { return GetRecvPropOffset(__table_DT_CSGameRulesProxy, 0xe8897cad); }
int CSGameRules::__prop_IsValveDS = __init_IsValveDS();
} // namespace aw::csgo::sdk
