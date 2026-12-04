#include "baseplayer.hpp"
#include "sdk_cvars.hpp"
#include "engineclient.hpp"
#include "gamerules.hpp"
#include "weapon_csbase.hpp"
#include "classhelper.hpp"
#include "sdk.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include <cstring>

namespace aw::csgo::sdk {
unsigned int CSPlayer::m_duckUntilOnGround = __init_m_duckUntilOnGround();
unsigned int CSPlayer::__init_m_duckUntilOnGround() {
    const auto& client = GetCachedModuleInfo(0xc9f4e76b);
    const auto reference = FindPattern(client.textStart, client.textSize,
        {0x80, 0xb8, 0, 0, 0, 0, 0, 0x74, 0, 0xf6, 0x41, 0, 0, 0x74, 0, 0xc6,
         0x80, 0, 0, 0, 0, 0, 0x8b, 0xcf, 0xe8, 0, 0, 0, 0, 0x84, 0xc0, 0x75, 0, 0x8b, 0x47, 0, 0x83, 0x60},
        {0xff, 0xff, 0, 0, 0, 0, 0, 0xff, 0, 0xff, 0xff, 0, 0, 0xff, 0, 0xff,
         0xff, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0, 0xff, 0xff}, true);
    unsigned int offset;
    std::memcpy(&offset, reinterpret_cast<const void*>(reference + 2), sizeof(offset));
    return offset;
}

CSPlayer* GetCSPlayer(int index) {
    auto* list = ClientEntityList::Get();
    auto* entity = list->vtable->getClientEntity(list, index);
    return entity && entity->IsA<CSPlayer>(true) ? static_cast<CSPlayer*>(entity) : nullptr;
}

int CSPlayer::__init_HasDefuser() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xb68e16dd); }
int CSPlayer::__prop_HasDefuser = __init_HasDefuser();
bool CSPlayer::IsEnemyTo(BaseEntity* entity) {
    if (entity->IsA<CSPlayer>(true) && game_type->SilentGetInt() == 6 && game_mode->SilentGetInt() == 0) {
        int survivalTeam = entity->Property<int>(__prop_GetSurvivalTeam);
        if (survivalTeam != -1 && survivalTeam == Property<int>(__prop_GetSurvivalTeam)) return false;
    }
    if (game_type->SilentGetInt() == 6 || mp_teammates_are_enemies->SilentGetBool()) return true;
    return GetTeamNumber() != entity->GetTeamNumber();
}
Vector3 CSPlayer::ReplicateViewOffset() {
    if (this == GetLocalPlayer()) return Property<Vector3>(__prop_GetViewOffset);
    return {0, 0, (1.0f - Property<float>(__prop_GetDuckAmount)) * 18.0f + 46.0f};
}

float CSPlayer::TraceAttack(CSPlayer* attacker, float damage, int group) {
    float armorRatio = 1.0f, headshotMultiplier = 4.0f;
    auto* entity = attacker->Property<BaseHandle>(BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (auto* weapon = reinterpret_cast<WeaponCSBase*>(entity)) {
        if (auto* data = weapon->GetCSWpnData()) {
            armorRatio = data->armorRatio;
            headshotMultiplier = data->headshotMultiplier;
        }
        if (weapon->GetItemDefinitionIndex() == 31) group = 0;
    }
    return TraceDamage(damage, armorRatio, group, headshotMultiplier);
}

float CSPlayer::TraceDamage(float damage, float armorRatio, int group, float headshotMultiplier) {
    if (mp_damage_headshot_only->SilentGetBool() && group != 1) return 0.0f;
    const bool ct = GetTeamNumber() == 3;
    const float bodyScale = (ct ? mp_damage_scale_ct_body : mp_damage_scale_t_body)->SilentGetFloat();
    float headScale = (ct ? mp_damage_scale_ct_head : mp_damage_scale_t_head)->SilentGetFloat();
    const bool heavy = Property<bool>(__prop_HasHeavyArmor);
    if (heavy) headScale *= 0.5f;
    switch (group) {
    case 1: damage = damage * headshotMultiplier * headScale; break;
    case 2: case 4: case 5: damage *= bodyScale; break;
    case 3: damage = damage * 1.25f * bodyScale; break;
    case 6: case 7: damage = damage * 0.75f * bodyScale; break;
    }
    if (heavy && CSGameRules::Get() && game_type->SilentGetInt() == 4 && IsBot())
        damage *= mp_heavybot_damage_reduction_scale->SilentGetFloat();

    const int armor = Property<int>(__prop_ArmorValue);
    if (armor <= 0) return damage;
    switch (group) {
    case 1: if (!Property<bool>(__prop_HasHelmet)) return damage; break;
    case 0: case 2: case 3: case 4: case 5: case 8: break;
    default: return damage;
    }
    const float armorCost = heavy ? 0.33f : 0.5f;
    const float armorScale = heavy ? 0.33f : 1.0f;
    float ratio = 0.5f * armorRatio;
    if (heavy) ratio *= 0.5f;
    const float remaining = damage * ratio;
    if (armorScale * armorCost * (damage - remaining) > armor)
        return damage - static_cast<float>(armor) / armorCost;
    return remaining;
}

RecvTable* CSPlayer::__init_DT_CSPlayer() { return GetRecvTableInternal(0x8b5a9bc0); }
RecvTable* CSPlayer::__table_DT_CSPlayer = __init_DT_CSPlayer();
int CSPlayer::__init_ArmorValue() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xe32da027); }
int CSPlayer::__prop_ArmorValue = __init_ArmorValue();
int CSPlayer::__init_HasHelmet() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x9b33d799); }
int CSPlayer::__prop_HasHelmet = __init_HasHelmet();
int CSPlayer::__init_HasGunGameImmunity() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xcafe0e6e); }
int CSPlayer::__prop_HasGunGameImmunity = __init_HasGunGameImmunity();
int CSPlayer::__init_HasHeavyArmor() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xc4220294); }
int CSPlayer::__prop_HasHeavyArmor = __init_HasHeavyArmor();
int CSPlayer::__init_GetAccount() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x8a3b62c7); }
int CSPlayer::__prop_GetAccount = __init_GetAccount();
int CSPlayer::__init_GetEyeAngles() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x84e764da); }
int CSPlayer::__prop_GetEyeAngles = __init_GetEyeAngles();
int CSPlayer::__init_GetFlashAlpha() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xdc6fe078) - 8; }
int CSPlayer::__prop_GetFlashAlpha = __init_GetFlashAlpha();
int CSPlayer::__init_GetFlashDuration() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x694f2335); }
int CSPlayer::__prop_GetFlashDuration = __init_GetFlashDuration();
int CSPlayer::__init_GetFlashMaxAlpha() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xdc6fe078); }
int CSPlayer::__prop_GetFlashMaxAlpha = __init_GetFlashMaxAlpha();
int CSPlayer::__init_GetHasMovedSinceSpawn() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x270d89e3); }
int CSPlayer::__prop_GetHasMovedSinceSpawn = __init_GetHasMovedSinceSpawn();
int CSPlayer::__init_GetLowerBodyYawTarget() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xf64ce26c); }
int CSPlayer::__prop_GetLowerBodyYawTarget = __init_GetLowerBodyYawTarget();
int CSPlayer::__init_GetMolotovDamageTime() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x618831e2); }
int CSPlayer::__prop_GetMolotovDamageTime = __init_GetMolotovDamageTime();
int CSPlayer::__init_GetMoveState() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x5e7b8a8c); }
int CSPlayer::__prop_GetMoveState = __init_GetMoveState();
int CSPlayer::__init_GetShotsFired() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x1755e6cc); }
int CSPlayer::__prop_GetShotsFired = __init_GetShotsFired();
int CSPlayer::__init_GetStamina() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x251fefa9); }
int CSPlayer::__prop_GetStamina = __init_GetStamina();
int CSPlayer::__init_GetSurvivalTeam() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xc31cca35); }
int CSPlayer::__prop_GetSurvivalTeam = __init_GetSurvivalTeam();
int CSPlayer::__init_GetThirdpersonRecoil() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xcadbc88c); }
int CSPlayer::__prop_GetThirdpersonRecoil = __init_GetThirdpersonRecoil();
int CSPlayer::__init_GetVelocityModifier() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x0b0f95d5); }
int CSPlayer::__prop_GetVelocityModifier = __init_GetVelocityModifier();
int CSPlayer::__init_IsDefusing() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x269fa4fe); }
int CSPlayer::__prop_IsDefusing = __init_IsDefusing();
int CSPlayer::__init_IsPlayerGhost() { return GetRecvPropOffset(__table_DT_CSPlayer, 0xd2688151); }
int CSPlayer::__prop_IsPlayerGhost = __init_IsPlayerGhost();
int CSPlayer::__init_IsScoped() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x1076cf26); }
int CSPlayer::__prop_IsScoped = __init_IsScoped();
int CSPlayer::__init_IsStrafing() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x9a9806bc); }
int CSPlayer::__prop_IsStrafing = __init_IsStrafing();
int CSPlayer::__init_IsWalking() { return GetRecvPropOffset(__table_DT_CSPlayer, 0x5903d6fc); }
int CSPlayer::__prop_IsWalking = __init_IsWalking();
} // namespace aw::csgo::sdk
