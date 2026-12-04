#include "baseplayer.hpp"
#include "classhelper.hpp"
#include "sdk.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include <cstring>

namespace aw::csgo::sdk {

int BaseCombatCharacter::m_Weapon_ShootPosition;
void BaseCombatCharacter::Init() {
    const auto call = FindPattern(clientdll.textStart, clientdll.textSize,
        {0xff, 0x90, 0x00, 0x00, 0x00, 0x00, 0x50, 0x8d, 0x46, 0x00, 0x50, 0x8b,
         0x47, 0x00, 0x8d, 0x4f, 0x00, 0xff, 0x50, 0x00, 0x8b, 0xd3, 0x8b, 0xc8,
         0xe8, 0x00, 0x00, 0x00, 0x00, 0x8b, 0x03, 0x83, 0xc4, 0x00, 0x8b, 0xcb,
         0x68, 0x00, 0x00, 0x00, 0x00, 0xff, 0x90},
        {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
         0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff,
         0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
         0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff}, true);
    int byteOffset;
    std::memcpy(&byteOffset, reinterpret_cast<const void*>(call + 2), sizeof(byteOffset));
    m_Weapon_ShootPosition = byteOffset / 4;
}

RecvTable* BaseCombatCharacter::__init_DT_BaseCombatCharacter() { return GetRecvTableInternal(0x6a8b58d2); }
RecvTable* BaseCombatCharacter::__table_DT_BaseCombatCharacter = __init_DT_BaseCombatCharacter();
int BaseCombatCharacter::__init_GetActiveWeapon() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0x4df2a3cd); }
int BaseCombatCharacter::__prop_GetActiveWeapon = __init_GetActiveWeapon();
int BaseCombatCharacter::__init_LastHitGroup() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0xcea2785f); }
int BaseCombatCharacter::__prop_LastHitGroup = __init_LastHitGroup();
int BaseCombatCharacter::__init_GetLastInjuryRelativeDirection() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0x4556bb7e); }
int BaseCombatCharacter::__prop_GetLastInjuryRelativeDirection = __init_GetLastInjuryRelativeDirection();
int BaseCombatCharacter::__init_GetMyWeapons() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0x7843f507); }
int BaseCombatCharacter::__prop_GetMyWeapons = __init_GetMyWeapons();
int BaseCombatCharacter::__init_GetMyWearables() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0xbd9d0113); }
int BaseCombatCharacter::__prop_GetMyWearables = __init_GetMyWearables();
int BaseCombatCharacter::__init_GetNextAttack() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0x43e3ece2); }
int BaseCombatCharacter::__prop_GetNextAttack = __init_GetNextAttack();
int BaseCombatCharacter::__init_GetTimeOfLastInjury() { return GetRecvPropOffset(__table_DT_BaseCombatCharacter, 0xb714becb); }
int BaseCombatCharacter::__prop_GetTimeOfLastInjury = __init_GetTimeOfLastInjury();
} // namespace aw::csgo::sdk
