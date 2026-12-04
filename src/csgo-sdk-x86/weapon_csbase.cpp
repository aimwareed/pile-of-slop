#include "weapon_csbase.hpp"
#include "baseplayer.hpp"
#include "classhelper.hpp"
#include "sdk.hpp"
#include "../aw-core-x86/findpattern.hpp"

namespace aw::csgo::sdk {
float WeaponCSBase::GetSpread(bool alternate) {
    const auto* data = GetCSWpnData();
    return data ? data->spread[alternate] : 1.0f;
}
bool WeaponCSBase::IsKnife() {
    const auto* data = GetCSWpnData();
    return data && data->type == 0 && GetItemDefinitionIndex() != 31;
}
bool WeaponCSBase::IsHitscan() {
    const auto* data = GetCSWpnData();
    if (data && ((data->type >= 1 && data->type <= 6) || data->type == 8)) return true;
    return GetItemDefinitionIndex() == 31;
}
bool WeaponCSBase::IsMostAccurate(bool alternate) {
    float current = GetInaccuracy();
    auto* owner = reinterpret_cast<const BaseHandle*>(
        reinterpret_cast<const char*>(this) + BaseCombatWeapon::__prop_GetOwner)->Get();
    bool ducking = owner && (owner->Property<int>(BasePlayer::__prop_GetFlags) & 4);
    const auto* data = GetCSWpnData();
    float minimum = 1.0f;
    if (data) minimum = ducking ? data->inaccuracyCrouch[alternate] : data->inaccuracyStand[alternate];
    return minimum + 0.001f >= current;
}

RecvTable* WeaponCSBaseGun::__init_DT_WeaponCSBaseGun() { return GetRecvTableInternal(0x5cce7682); }
RecvTable* WeaponCSBaseGun::__table_DT_WeaponCSBaseGun = __init_DT_WeaponCSBaseGun();
int WeaponCSBaseGun::__init_GetBurstShotsRemaining() { return GetRecvPropOffset(__table_DT_WeaponCSBaseGun, 0x29780f7a); }
int WeaponCSBaseGun::__prop_GetBurstShotsRemaining = __init_GetBurstShotsRemaining();
int WeaponCSBaseGun::__init_GetNextBurstShot() { return GetRecvPropOffset(__table_DT_WeaponCSBaseGun, 0x29780f7a) + 4; }
int WeaponCSBaseGun::__prop_GetNextBurstShot = __init_GetNextBurstShot();
int WeaponCSBaseGun::__init_GetZoomLevel() { return GetRecvPropOffset(__table_DT_WeaponCSBaseGun, 0x800378c8); }
int WeaponCSBaseGun::__prop_GetZoomLevel = __init_GetZoomLevel();

RecvTable* WeaponCSBase::__init_DT_WeaponCSBase() { return GetRecvTableInternal(0x4510586c); }
RecvTable* WeaponCSBase::__table_DT_WeaponCSBase = __init_DT_WeaponCSBase();
int WeaponCSBase::__init_GetAccuracyPenalty() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0xaafb7346); }
int WeaponCSBase::__prop_GetAccuracyPenalty = __init_GetAccuracyPenalty();
int WeaponCSBase::__init_GetIronSightController() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0xee6249a1) - 4; }
int WeaponCSBase::__prop_GetIronSightController = __init_GetIronSightController();
int WeaponCSBase::__init_GetIronSightMode() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0xee6249a1); }
int WeaponCSBase::__prop_GetIronSightMode = __init_GetIronSightMode();
int WeaponCSBase::__init_GetLastShotTime() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0xda8ab46b); }
int WeaponCSBase::__prop_GetLastShotTime = __init_GetLastShotTime();
int WeaponCSBase::__init_GetPostponeFireReadyTime() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0xbf57c791); }
int WeaponCSBase::__prop_GetPostponeFireReadyTime = __init_GetPostponeFireReadyTime();
int WeaponCSBase::__init_GetRecoilIndex() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0x0683b2c1); }
int WeaponCSBase::__prop_GetRecoilIndex = __init_GetRecoilIndex();
int WeaponCSBase::__init_GetWeaponMode() { return GetRecvPropOffset(__table_DT_WeaponCSBase, 0x1d3aeb45); }
int WeaponCSBase::__prop_GetWeaponMode = __init_GetWeaponMode();
} // namespace aw::csgo::sdk

namespace aw::csgo::sdk {
int WeaponCSBase::m_GetSpread, WeaponCSBase::m_GetInaccuracy, WeaponCSBase::m_UpdateAccuracyPenalty;
int WeaponCSBase::m_GetMaxSpeed;
int WeaponCSBase::m_GetCSWpnData;

void WeaponCSBase::Init() {
    auto getSlot = [](unsigned instruction, unsigned offset) {
        int displacement;
        std::memcpy(&displacement, reinterpret_cast<const void*>(instruction + offset), sizeof(displacement));
        return displacement / 4;
    };
    const auto speed = FindPattern(clientdll.textStart, clientdll.textSize,
        {0x8b, 0x92, 0x00, 0x00, 0x00, 0x00, 0xff, 0xd2, 0xd9, 0x5c, 0x24, 0x00,
         0xf3, 0x0f, 0x10, 0x44, 0x24, 0x00, 0x0f, 0x2e, 0x05, 0x00, 0x00, 0x00,
         0x00, 0xf3, 0x0f, 0x11, 0x44, 0x24, 0x00, 0x9f, 0xf6, 0xc4, 0x00, 0x7a,
         0x00, 0x8b, 0x44, 0x24, 0x00, 0xf3, 0x0f, 0x10, 0x80},
        {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00,
         0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff,
         0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff}, true);
    m_GetMaxSpeed = getSlot(speed, 2);
    const auto data = FindPattern(clientdll.textStart, clientdll.textSize,
        {0xff, 0x92, 0x00, 0x00, 0x00, 0x00, 0x83, 0xb8, 0x00, 0x00, 0x00, 0x00,
         0x00, 0x75, 0x00, 0x8b, 0x07, 0x8b, 0xcf, 0xff, 0x90, 0x00, 0x00, 0x00,
         0x00, 0x8b, 0xf8, 0x83, 0xff, 0x00, 0x74, 0x00, 0x68, 0x00, 0x00, 0x00,
         0x00, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x8b, 0xc8, 0xe8, 0x00, 0x00, 0x00,
         0x00, 0x3b, 0xc7, 0x74, 0x00, 0x57},
        {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00,
         0x00, 0xff, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0xff, 0xff, 0x00, 0xff}, true);
    m_GetCSWpnData = getSlot(data, 2);
    const auto spread = FindPattern(clientdll.textStart, clientdll.textSize,
        {0x8b, 0x80, 0x00, 0x00, 0x00, 0x00, 0xff, 0xd0, 0x8b, 0x03, 0x51, 0xd9,
         0x1c, 0x24, 0x8b, 0xcb, 0x8b, 0x80, 0x00, 0x00, 0x00, 0x00, 0xff, 0xd0,
         0x8b, 0x45, 0x00, 0x8d, 0x55, 0x00, 0x51, 0x8b, 0x4d, 0x00, 0xd9, 0x1c,
         0x24, 0x0f, 0xb6, 0xc0, 0x50, 0x6a, 0x00, 0x8d, 0x45, 0x00, 0x50, 0x8b,
         0x01, 0x52, 0xff, 0x90, 0x00, 0x00, 0x00, 0x00, 0x50, 0x8d, 0x46, 0x00,
         0x50},
        {0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
         0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
         0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff,
         0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff,
         0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00,
         0xff}, true);
    m_GetSpread = getSlot(spread, 2);
    m_GetInaccuracy = getSlot(spread, 18);
    m_UpdateAccuracyPenalty = m_GetInaccuracy + 1;
}

float WeaponCSBase::GetMaxSpeed() {
    using Speed = float (__thiscall *)(WeaponCSBase*);
    return reinterpret_cast<const Speed*>(vtable)[m_GetMaxSpeed](this);
}
}
