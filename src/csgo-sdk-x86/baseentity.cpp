#include "baseplayer.hpp"
#include "classhelper.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "grenade.hpp"
#include "playerresource.hpp"
#include "weapon_csbase.hpp"
#include <cstring>

namespace aw::csgo::sdk {

Vector3 BaseEntity::GetWorldSpaceCenter(const Vector3* origin) {
    Vector3 center = vtable->getAbsOrigin(this);
    if (origin) center = *origin;
    if (auto* collision = vtable->getCollideable(this)) {
        const auto& mins = collision->vtable->mins(collision);
        const auto& maxs = collision->vtable->maxs(collision);
        center.x += (mins.x + maxs.x) * 0.5f;
        center.y += (mins.y + maxs.y) * 0.5f;
        center.z += (mins.z + maxs.z) * 0.5f;
    }
    return center;
}

bool BaseEntity::IsBaseClass(RecvTable* wanted, bool includeDerived) {
    auto* net = vtable->getNetworkable(this);
    if (!net) return false;
    auto* table = net->vtable->getClientClass(net)->table;
    while (table != wanted) {
        if (!includeDerived || table->count <= 0 || std::memcmp(table->props[0].name, "base", 4) != 0)
            return false;
        table = table->props[0].dataTable;
    }
    return true;
}

unsigned int BaseEntity::m_IsNPC = __init_m_IsNPC();
int BaseEntity::GetTeamNumber() {
    if (networkable.vtable->isDormant(&networkable)) {
        auto index = static_cast<unsigned int>(networkable.vtable->entityIndex(&networkable));
        if (index - 1 <= 64)
            if (auto* resource = PlayerResource::Get()) return resource->Team(index);
    }
    return Property<int>(__prop_GetTeamNumberImpl);
}

using EntityPredicate = bool (__thiscall *)(BaseEntity*);
template<> bool BaseEntity::IsA<BasePlayer>(bool) {
    return reinterpret_cast<const EntityPredicate*>(vtable)[m_IsNPC - 4](this);
}
template<> bool BaseEntity::IsA<CSPlayer>(bool) {
    return reinterpret_cast<const EntityPredicate*>(vtable)[m_IsNPC - 4](this);
}
template<> bool BaseEntity::IsA<WeaponCSBase>(bool) {
    return reinterpret_cast<const EntityPredicate*>(vtable)[m_IsNPC + 4](this);
}
template<> bool BaseEntity::IsA<WeaponCSBaseGun>(bool includeDerived) {
    return IsA<WeaponCSBase>(true) && IsBaseClass(WeaponCSBaseGun::__table_DT_WeaponCSBaseGun, includeDerived);
}
template<> bool BaseEntity::IsA<BaseAnimating>(bool) {
    using GetAnimating = BaseAnimating* (__thiscall *)(BaseEntity*);
    return reinterpret_cast<const GetAnimating*>(vtable)[44](this) != nullptr;
}
template<> bool BaseEntity::IsA<BaseCSGrenadeProjectile>(bool includeDerived) {
    if (includeDerived && (IsBaseClass(BaseCSGrenadeProjectile::__table_DT_BaseCSGrenadeProjectile, false) ||
        IsBaseClass(SmokeGrenadeProjectile::__table_DT_SmokeGrenadeProjectile, false) ||
        IsBaseClass(SnowballProjectile::__table_DT_SnowballProjectile, false) ||
        IsBaseClass(MolotovProjectile::__table_DT_MolotovProjectile, false) ||
        IsBaseClass(DecoyProjectile::__table_DT_DecoyProjectile, false))) return true;
    return IsBaseClass(BaseCSGrenadeProjectile::__table_DT_BaseCSGrenadeProjectile, false);
}

RecvTable* BaseEntity::__init_DT_BaseEntity() { return GetRecvTableInternal(0x343ba298); }
RecvTable* BaseEntity::__table_DT_BaseEntity = __init_DT_BaseEntity();
int BaseEntity::__init_GetAngRotation() { return GetRecvPropOffset(__table_DT_BaseEntity, 0xdb1a8d47); }
int BaseEntity::__prop_GetAngRotation = __init_GetAngRotation();
int BaseEntity::__init_GetCollisionGroup() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x6b37fed3); }
int BaseEntity::__prop_GetCollisionGroup = __init_GetCollisionGroup();
int BaseEntity::__init_GetEFlags() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x66261a65) - 8; }
int BaseEntity::__prop_GetEFlags = __init_GetEFlags();
int BaseEntity::__init_GetEffects() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x66261a65); }
int BaseEntity::__prop_GetEffects = __init_GetEffects();
int BaseEntity::__init_GetMoveChild() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x7bb4937a) + 4; }
int BaseEntity::__prop_GetMoveChild = __init_GetMoveChild();
int BaseEntity::__init_GetMoveParent() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x7bb4937a); }
int BaseEntity::__prop_GetMoveParent = __init_GetMoveParent();
int BaseEntity::__init_GetMovePeer() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x7bb4937a) + 8; }
int BaseEntity::__prop_GetMovePeer = __init_GetMovePeer();
int BaseEntity::__init_GetMoveType() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x97f1fbbe) + 4; }
int BaseEntity::__prop_GetMoveType = __init_GetMoveType();
int BaseEntity::__init_GetOldSimulationTime() { return GetRecvPropOffset(__table_DT_BaseEntity, 0xfec4d9e8) + 4; }
int BaseEntity::__prop_GetOldSimulationTime = __init_GetOldSimulationTime();
int BaseEntity::__init_GetOrigin() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x71ab0765); }
int BaseEntity::__prop_GetOrigin = __init_GetOrigin();
int BaseEntity::__init_GetOwnerEntity() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x7406d8d9); }
int BaseEntity::__prop_GetOwnerEntity = __init_GetOwnerEntity();
int BaseEntity::__init_GetRenderColor() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x03b7437e); }
int BaseEntity::__prop_GetRenderColor = __init_GetRenderColor();
int BaseEntity::__init_GetRenderFX() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x24a64f34); }
int BaseEntity::__prop_GetRenderFX = __init_GetRenderFX();
int BaseEntity::__init_GetRenderMode() { return GetRecvPropOffset(__table_DT_BaseEntity, 0xd6fcd6cf); }
int BaseEntity::__prop_GetRenderMode = __init_GetRenderMode();
int BaseEntity::__init_GetSimulationTime() { return GetRecvPropOffset(__table_DT_BaseEntity, 0xfec4d9e8); }
int BaseEntity::__prop_GetSimulationTime = __init_GetSimulationTime();
int BaseEntity::__init_GetTeamNumberImpl() { return GetRecvPropOffset(__table_DT_BaseEntity, 0x5c2ec073); }
int BaseEntity::__prop_GetTeamNumberImpl = __init_GetTeamNumberImpl();
} // namespace aw::csgo::sdk
