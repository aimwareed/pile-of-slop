#pragma once
#include "baseplayer.hpp"

namespace aw::csgo::sdk {
class RecvTable;
enum class CSWeaponID : int { Flashbang = 43, HEGrenade, SmokeGrenade, Molotov, Decoy, Incendiary, Snowball = 84 };

class BaseCSGrenadeProjectile : public BaseEntity {
public:
    CSWeaponID GetWeaponID();
    static RecvTable* __init_DT_BaseCSGrenadeProjectile();
    static RecvTable* __table_DT_BaseCSGrenadeProjectile;
    static int __init_GetExplodeEffectTickBegin();
    static int __prop_GetExplodeEffectTickBegin;
    static int __init_GetSpawnTime();
    static int __prop_GetSpawnTime;
};

class BaseGrenade {
public:
    static RecvTable* __init_DT_BaseGrenade();
    static RecvTable* __table_DT_BaseGrenade;
    static int __init_GetDamage();
    static int __prop_GetDamage;
    static int __init_GetDamageRadius();
    static int __prop_GetDamageRadius;
    static int __init_GetThrower();
    static int __prop_GetThrower;
    static int __init_GetVelocity();
    static int __prop_GetVelocity;
};

class DecoyProjectile {
public:
    static RecvTable* __init_DT_DecoyProjectile();
    static RecvTable* __table_DT_DecoyProjectile;
};

class SmokeGrenadeProjectile {
public:
    static RecvTable* __init_DT_SmokeGrenadeProjectile();
    static RecvTable* __table_DT_SmokeGrenadeProjectile;
    static int __init_GetSmokeEffectTickBegin();
    static int __prop_GetSmokeEffectTickBegin;
};

class BaseCSGrenade {
public:
    static RecvTable* __init_DT_BaseCSGrenade();
    static RecvTable* __table_DT_BaseCSGrenade;
    static int __init_GetThrowStrength();
    static int __prop_GetThrowStrength;
    static int __init_GetThrowTime();
    static int __prop_GetThrowTime;
    static int __init_IsPinPulled();
    static int __prop_IsPinPulled;
    static int __init_IsRedraw();
    static int __prop_IsRedraw;
};

class MolotovProjectile {
public:
    static RecvTable* __init_DT_MolotovProjectile();
    static RecvTable* __table_DT_MolotovProjectile;
};

class SnowballProjectile {
public:
    static RecvTable* __init_DT_SnowballProjectile();
    static RecvTable* __table_DT_SnowballProjectile;
};
} // namespace aw::csgo::sdk
