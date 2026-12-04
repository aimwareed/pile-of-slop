#include "inferno.hpp"
#include "classhelper.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {

bool Inferno::IsTouching(BaseEntity* entity) {
    const auto& origin = vtable->getAbsOrigin(this);
    for (int i = 0; i < Property<int>(__prop_GetFireCount); ++i) {
        const Vector3 center{
            origin.x + Property<int>(__prop_GetFireDeltaX + 4 * i),
            origin.y + Property<int>(__prop_GetFireDeltaY + 4 * i),
            origin.z + Property<int>(__prop_GetFireDeltaZ + 4 * i) + 40.0f
        };
        auto* collision = entity->vtable->getCollideable(entity);
        const auto mins = collision->vtable->mins(collision);
        collision = entity->vtable->getCollideable(entity);
        const auto maxs = collision->vtable->maxs(collision);
        const auto& at = entity->vtable->getAbsOrigin(entity);
        Vector3 closest;
        CalcClosestPointOnAABB(mins, maxs, {center.x - at.x, center.y - at.y, center.z - at.z}, closest);
        const Vector3 delta{closest.x + at.x - center.x, closest.y + at.y - center.y, closest.z + at.z - center.z};
        if (delta.LengthSqr() < 60.0f * 60.0f) return true;
    }
    return false;
}

RecvTable* Inferno::__init_DT_Inferno() { return GetRecvTableInternal(0x5f82633e); }
RecvTable* Inferno::__table_DT_Inferno = __init_DT_Inferno();
int Inferno::__init_GetFireCount() { return GetRecvPropOffset(__table_DT_Inferno, 0xf9f13738); }
int Inferno::__prop_GetFireCount = __init_GetFireCount();
int Inferno::__init_GetFireDeltaX() { return GetRecvPropOffset(__table_DT_Inferno, 0x4cd19856); }
int Inferno::__prop_GetFireDeltaX = __init_GetFireDeltaX();
int Inferno::__init_GetFireDeltaY() { return GetRecvPropOffset(__table_DT_Inferno, 0x878d4bf3); }
int Inferno::__prop_GetFireDeltaY = __init_GetFireDeltaY();
int Inferno::__init_GetFireDeltaZ() { return GetRecvPropOffset(__table_DT_Inferno, 0x0119395d); }
int Inferno::__prop_GetFireDeltaZ = __init_GetFireDeltaZ();
int Inferno::__init_IsFireBurning() { return GetRecvPropOffset(__table_DT_Inferno, 0xbdd17ea6); }
int Inferno::__prop_IsFireBurning = __init_IsFireBurning();
} // namespace aw::csgo::sdk
