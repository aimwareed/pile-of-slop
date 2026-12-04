#pragma once
#include <cstddef>

namespace aw::csgo::sdk {
struct SurfaceData {
    std::byte fields0[80];
    float maxSpeedFactor, jumpFactor;
    float penetrationModifier, damageModifier;
    unsigned short material;
};
class IPhysicsSurfaceProps {
public:
    struct VTable {
        void* slots0to4[5];
        SurfaceData* (__thiscall *getSurfaceData)(IPhysicsSurfaceProps*, int);
    };
    const VTable* vtable;
    static IPhysicsSurfaceProps* Get();
    static IPhysicsSurfaceProps* GetDynamic();
    static IPhysicsSurfaceProps* s_ptr;
};
}
