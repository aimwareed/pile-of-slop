#pragma once
#include <cstdint>
#include <cstring>

namespace aw::csgo::sdk {
class RecvTable;
class EconEntity {
public:
    static RecvTable* __init_DT_EconEntity();
    static RecvTable* __table_DT_EconEntity;
    static int __init_GetAccountID();
    static int __prop_GetAccountID;
    static int __init_GetCustomName();
    static int __prop_GetCustomName;
    static int __init_GetFallbackPaintKit();
    static int __prop_GetFallbackPaintKit;
    static int __init_GetFallbackSeed();
    static int __prop_GetFallbackSeed;
    static int __init_GetFallbackStatTrak();
    static int __prop_GetFallbackStatTrak;
    static int __init_GetFallbackWear();
    static int __prop_GetFallbackWear;
    static int __init_GetItem();
    static int __prop_GetItem;
    static int __init_GetItemDefinitionIndex();
    static int __prop_GetItemDefinitionIndex;
    static int __init_GetItemIDHigh();
    static int __prop_GetItemIDHigh;
    static int __init_GetItemIDLow();
    static int __prop_GetItemIDLow;
    static int __init_GetOriginalOwnerXuid();
    static int __prop_GetOriginalOwnerXuid;
    std::uint16_t GetItemDefinitionIndex() const {
        std::uint16_t index;
        std::memcpy(&index, reinterpret_cast<const char*>(this) + __prop_GetItemDefinitionIndex, sizeof(index));
        return index;
    }
};

class WeaponCSBase : public EconEntity {
public:
    static RecvTable* __init_DT_WeaponCSBase();
    static RecvTable* __table_DT_WeaponCSBase;
    static int __init_GetAccuracyPenalty();
    static int __prop_GetAccuracyPenalty;
    static int __init_GetIronSightController();
    static int __prop_GetIronSightController;
    static int __init_GetIronSightMode();
    static int __prop_GetIronSightMode;
    static int __init_GetLastShotTime();
    static int __prop_GetLastShotTime;
    static int __init_GetPostponeFireReadyTime();
    static int __prop_GetPostponeFireReadyTime;
    static int __init_GetRecoilIndex();
    static int __prop_GetRecoilIndex;
    static int __init_GetWeaponMode();
    static int __prop_GetWeaponMode;
    struct WeaponData {
        char fields0[20];
        int maxClip1;
        char fields24[176];
        int type;
        char fields204[16];
        float cycleTime;
        char fields224[12];
        bool fullAuto;
        char fields237[3];
        int damage;
        float headshotMultiplier, armorRatio;
        int bullets;
        float penetration;
        float flinchVelocityModifierLarge, flinchVelocityModifierSmall;
        float range, rangeModifier;
        float throwVelocity;
        char fields280[40];
        float spread[2];
        float inaccuracyCrouch[2], inaccuracyStand[2];
    };
    static void Init();
    float GetMaxSpeed();
    float GetSpread(bool alternate);
    bool IsKnife();
    bool IsHitscan();
    bool IsMostAccurate(bool alternate);
    float GetInaccuracy() {
        using Getter = float (__thiscall *)(WeaponCSBase*);
        return reinterpret_cast<const Getter*>(vtable)[m_GetInaccuracy](this);
    }
    const WeaponData* GetCSWpnData() {
        return vtable[m_GetCSWpnData](this);
    }
private:
    using DataGetter = const WeaponData* (__thiscall *)(WeaponCSBase*);
    const DataGetter* vtable;
    static int m_GetMaxSpeed, m_GetCSWpnData, m_GetSpread, m_GetInaccuracy, m_UpdateAccuracyPenalty;
};

class BaseCombatWeapon {
public:
    int& GetActivity();
    int __offset_IsInReload();
    float& GetLastFireBulletTime();
    static RecvTable* __init_DT_BaseCombatWeapon();
    static RecvTable* __table_DT_BaseCombatWeapon;
    static int __init_GetClip1();
    static int __prop_GetClip1;
    static int __init_GetNextPrimaryAttack();
    static int __prop_GetNextPrimaryAttack;
    static int __init_GetNextSecondaryAttack();
    static int __prop_GetNextSecondaryAttack;
    static int __init_GetOwner();
    static int __prop_GetOwner;
    static int __init_GetViewModelIndex();
    static int __prop_GetViewModelIndex;
    static int __init_GetWeaponWorldModel();
    static int __prop_GetWeaponWorldModel;
    static int __init_GetWorldModelIndex();
    static int __prop_GetWorldModelIndex;
};

class WeaponCSBaseGun : public WeaponCSBase {
public:
    static RecvTable* __init_DT_WeaponCSBaseGun();
    static RecvTable* __table_DT_WeaponCSBaseGun;
    static int __init_GetBurstShotsRemaining();
    static int __prop_GetBurstShotsRemaining;
    static int __init_GetNextBurstShot();
    static int __prop_GetNextBurstShot;
    static int __init_GetZoomLevel();
    static int __prop_GetZoomLevel;
};
} // namespace aw::csgo::sdk
