#include "cls_entity.hpp"
#include "entitycache.hpp"

namespace aw::csgo::lua {
void ClsEntity::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    cache = &GetEntityCache();
    name = "Entity";
    metamethods["__tostring"] = Method<ClsEntity, &ClsEntity::__tostring>;
    AddMethod<&ClsEntity::GetName>("GetName");
    AddMethod<&ClsEntity::GetModelName>("GetModelName");
    AddMethod<&ClsEntity::GetClass>("GetClass");
    AddMethod<&ClsEntity::GetIndex>("GetIndex");
    AddMethod<&ClsEntity::GetTeamNumber>("GetTeamNumber");
    AddMethod<&ClsEntity::GetAbsOrigin>("GetAbsOrigin");
    AddMethod<&ClsEntity::GetAbsAngles>("GetAbsAngles");
    AddMethod<&ClsEntity::GetMins>("GetMins");
    AddMethod<&ClsEntity::GetMaxs>("GetMaxs");
    AddMethod<&ClsEntity::GetHitboxPosition>("GetHitboxPosition");
    AddMethod<&ClsEntity::GetBonePosition>("GetBonePosition");
    AddMethod<&ClsEntity::GetHealth>("GetHealth");
    AddMethod<&ClsEntity::GetMaxHealth>("GetMaxHealth");
    AddMethod<&ClsEntity::IsPlayer>("IsPlayer");
    AddMethod<&ClsEntity::IsAlive>("IsAlive");
    AddMethod<&ClsEntity::IsDormant>("IsDormant");
    AddMethod<&ClsEntity::GetProp>("GetProp");
    AddMethod<&ClsEntity::SetProp>("SetProp");
    AddMethod<&ClsEntity::GetPropFloat>("GetPropFloat");
    AddMethod<&ClsEntity::GetPropInt>("GetPropInt");
    AddMethod<&ClsEntity::GetPropBool>("GetPropBool");
    AddMethod<&ClsEntity::GetPropString>("GetPropString");
    AddMethod<&ClsEntity::GetPropVector>("GetPropVector");
    AddMethod<&ClsEntity::GetPropEntity>("GetPropEntity");
    AddMethod<&ClsEntity::SetPropFloat>("SetPropFloat");
    AddMethod<&ClsEntity::SetPropInt>("SetPropInt");
    AddMethod<&ClsEntity::SetPropBool>("SetPropBool");
    AddMethod<&ClsEntity::SetPropVector>("SetPropVector");
    AddMethod<&ClsEntity::SetPropEntity>("SetPropEntity");
    AddMethod<&ClsEntity::GetWeaponID>("GetWeaponID");
    AddMethod<&ClsEntity::GetWeaponType>("GetWeaponType");
    AddMethod<&ClsEntity::GetWeaponSpread>("GetWeaponSpread");
    AddMethod<&ClsEntity::GetWeaponInaccuracy>("GetWeaponInaccuracy");
    AddMethod<&ClsEntity::GetWeaponType>("GetWeaponType");
}
}
