#include "playerresource.hpp"
#include "classhelper.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include <cstring>

namespace aw::csgo::sdk {
unsigned int __init_s_playerResourcePtr() {
    const auto& client = GetCachedModuleInfo(0xc9f4e76b);
    const auto match = FindPattern(client.textStart, client.textSize,
        {0xa1, 0x00, 0x00, 0x00, 0x00, 0x57, 0x85, 0xc0, 0x74, 0x00, 0x8d, 0xb8,
         0x00, 0x00, 0x00, 0x00, 0xeb, 0x00, 0x33, 0xff, 0x8b, 0x46, 0x00, 0x8d,
         0x4e, 0x00, 0xff, 0x50, 0x00, 0x8b, 0xd0, 0x8d, 0x8f, 0x00, 0x00, 0x00,
         0x00, 0x85, 0xff, 0xb8, 0x00, 0x00, 0x00, 0x00, 0x5f},
        {0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
         0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff,
         0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff}, true);

    // The first instruction loads the player-resource pointer from an absolute address.
    unsigned int slot;
    std::memcpy(&slot, reinterpret_cast<const void*>(match + 1), sizeof(slot));
    return slot;
}

unsigned int s_playerResourcePtr = __init_s_playerResourcePtr();
PlayerResource* PlayerResource::Get() { return *reinterpret_cast<PlayerResource**>(s_playerResourcePtr); }

RecvTable* PlayerResource::__init_DT_PlayerResource() { return GetRecvTableInternal(0x6d5c99ad); }
int PlayerResource::__init_GetConnected() { return GetRecvPropOffset(__table_DT_PlayerResource, 0x8d33d89e); }
int PlayerResource::__init_GetDeaths() { return GetRecvPropOffset(__table_DT_PlayerResource, 0xa85cbb85); }
int PlayerResource::__init_GetHealth() { return GetRecvPropOffset(__table_DT_PlayerResource, 0xa1b91d87); }
int PlayerResource::__init_GetKills() { return GetRecvPropOffset(__table_DT_PlayerResource, 0xfc2e4a77); }
int PlayerResource::__init_GetPing() { return GetRecvPropOffset(__table_DT_PlayerResource, 0xba54109a); }
int PlayerResource::__init_GetTeam() { return GetRecvPropOffset(__table_DT_PlayerResource, 0x5b618b78); }

RecvTable* PlayerResource::__table_DT_PlayerResource = __init_DT_PlayerResource();
int PlayerResource::__prop_GetConnected = __init_GetConnected();
int PlayerResource::__prop_GetDeaths = __init_GetDeaths();
int PlayerResource::__prop_GetHealth = __init_GetHealth();
int PlayerResource::__prop_GetKills = __init_GetKills();
int PlayerResource::__prop_GetPing = __init_GetPing();
int PlayerResource::__prop_GetTeam = __init_GetTeam();

RecvTable* CSPlayerResource::__init_DT_CSPlayerResource() { return GetRecvTableInternal(0xb9ad59a3); }
int CSPlayerResource::__init_GetArmor() { return GetRecvPropOffset(__table_DT_CSPlayerResource, 0x6c6e8b2a); }
int CSPlayerResource::__init_GetCompetitiveRanking() { return GetRecvPropOffset(__table_DT_CSPlayerResource, 0x28b3e71f); }
int CSPlayerResource::__init_GetPlayerC4() { return GetRecvPropOffset(__table_DT_CSPlayerResource, 0xc72f5883); }

RecvTable* CSPlayerResource::__table_DT_CSPlayerResource = __init_DT_CSPlayerResource();
int CSPlayerResource::__prop_GetArmor = __init_GetArmor();
int CSPlayerResource::__prop_GetCompetitiveRanking = __init_GetCompetitiveRanking();
int CSPlayerResource::__prop_GetPlayerC4 = __init_GetPlayerC4();

int PlayerResource::__init_IsAlive() { return GetRecvPropOffset(__table_DT_PlayerResource, 0xa9b5df46); }
int PlayerResource::__prop_IsAlive = __init_IsAlive();
} // namespace aw::csgo::sdk
