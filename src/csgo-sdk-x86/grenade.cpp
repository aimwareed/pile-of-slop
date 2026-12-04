#include "grenade.hpp"
#include "classhelper.hpp"

namespace aw::csgo::sdk {

RecvTable* BaseCSGrenadeProjectile::__init_DT_BaseCSGrenadeProjectile() { return GetRecvTableInternal(0xc3fa8259); }
RecvTable* BaseCSGrenadeProjectile::__table_DT_BaseCSGrenadeProjectile = __init_DT_BaseCSGrenadeProjectile();
int BaseCSGrenadeProjectile::__init_GetExplodeEffectTickBegin() { return GetRecvPropOffset(__table_DT_BaseCSGrenadeProjectile, 0xba3087cc); }
int BaseCSGrenadeProjectile::__prop_GetExplodeEffectTickBegin = __init_GetExplodeEffectTickBegin();
int BaseCSGrenadeProjectile::__init_GetSpawnTime() { return GetRecvPropOffset(__table_DT_BaseCSGrenadeProjectile, 0xf4f327d5) + 24; }
int BaseCSGrenadeProjectile::__prop_GetSpawnTime = __init_GetSpawnTime();

RecvTable* BaseGrenade::__init_DT_BaseGrenade() { return GetRecvTableInternal(0xd767024b); }
RecvTable* BaseGrenade::__table_DT_BaseGrenade = __init_DT_BaseGrenade();
int BaseGrenade::__init_GetDamage() { return GetRecvPropOffset(__table_DT_BaseGrenade, 0x974c1645); }
int BaseGrenade::__prop_GetDamage = __init_GetDamage();
int BaseGrenade::__init_GetDamageRadius() { return GetRecvPropOffset(__table_DT_BaseGrenade, 0xb34be8d3); }
int BaseGrenade::__prop_GetDamageRadius = __init_GetDamageRadius();
int BaseGrenade::__init_GetThrower() { return GetRecvPropOffset(__table_DT_BaseGrenade, 0x4d233751); }
int BaseGrenade::__prop_GetThrower = __init_GetThrower();
int BaseGrenade::__init_GetVelocity() { return GetRecvPropOffset(__table_DT_BaseGrenade, 0x6e7fb8ac); }
int BaseGrenade::__prop_GetVelocity = __init_GetVelocity();

RecvTable* DecoyProjectile::__init_DT_DecoyProjectile() { return GetRecvTableInternal(0x1dd7e33d); }
RecvTable* DecoyProjectile::__table_DT_DecoyProjectile = __init_DT_DecoyProjectile();

RecvTable* SmokeGrenadeProjectile::__init_DT_SmokeGrenadeProjectile() { return GetRecvTableInternal(0xb1cd6390); }
RecvTable* SmokeGrenadeProjectile::__table_DT_SmokeGrenadeProjectile = __init_DT_SmokeGrenadeProjectile();
int SmokeGrenadeProjectile::__init_GetSmokeEffectTickBegin() { return GetRecvPropOffset(__table_DT_SmokeGrenadeProjectile, 0xb32e9abb); }
int SmokeGrenadeProjectile::__prop_GetSmokeEffectTickBegin = __init_GetSmokeEffectTickBegin();

RecvTable* BaseCSGrenade::__init_DT_BaseCSGrenade() { return GetRecvTableInternal(0x59213ee7); }
RecvTable* BaseCSGrenade::__table_DT_BaseCSGrenade = __init_DT_BaseCSGrenade();
int BaseCSGrenade::__init_GetThrowStrength() { return GetRecvPropOffset(__table_DT_BaseCSGrenade, 0x970b24cf); }
int BaseCSGrenade::__prop_GetThrowStrength = __init_GetThrowStrength();
int BaseCSGrenade::__init_GetThrowTime() { return GetRecvPropOffset(__table_DT_BaseCSGrenade, 0xf162f51d); }
int BaseCSGrenade::__prop_GetThrowTime = __init_GetThrowTime();
int BaseCSGrenade::__init_IsPinPulled() { return GetRecvPropOffset(__table_DT_BaseCSGrenade, 0xcad7bc6c); }
int BaseCSGrenade::__prop_IsPinPulled = __init_IsPinPulled();
int BaseCSGrenade::__init_IsRedraw() { return GetRecvPropOffset(__table_DT_BaseCSGrenade, 0x9a28fd29); }
int BaseCSGrenade::__prop_IsRedraw = __init_IsRedraw();

RecvTable* MolotovProjectile::__init_DT_MolotovProjectile() { return GetRecvTableInternal(0x22522d81); }
RecvTable* MolotovProjectile::__table_DT_MolotovProjectile = __init_DT_MolotovProjectile();

RecvTable* SnowballProjectile::__init_DT_SnowballProjectile() { return GetRecvTableInternal(0x1ee9082c); }
RecvTable* SnowballProjectile::__table_DT_SnowballProjectile = __init_DT_SnowballProjectile();
} // namespace aw::csgo::sdk
