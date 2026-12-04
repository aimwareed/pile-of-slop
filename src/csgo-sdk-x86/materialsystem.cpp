#include "materialsystem.hpp"
#include "interface.hpp"
#include "memalloc.hpp"
#include <cmath>
#include <windows.h>

namespace aw::csgo::sdk {
bool (__fastcall *R_LoadNamedSkys)(const char*);
MaterialSystem* MaterialSystem::s_ptr = GetDynamic();
MaterialSystem* MaterialSystem::GetDynamic() {
    return static_cast<MaterialSystem*>(GetModuleInterface(0x56ea65e9, 0x75516657));
}
MaterialSystem* MaterialSystem::Get() { return s_ptr; }

void CustomMaterialOwner::ClearCustomMaterials() {
    for (int i = 0; i < count; ++i) {
        auto* material = materials[i];
        if (!material) continue;
        if (InterlockedDecrement(&material->references) == 0) {
            auto* allocator = GetMemAlloc();
            allocator->vtable->free(allocator, material);
        }
        materials[i] = nullptr;
    }
    count = 0;
}

void LightDesc::RecalculateDerivedValues() {
    flags = 8;
    if (attenuation0 != 0.0f) flags |= 1;
    if (attenuation1 != 0.0f) flags |= 2;
    if (attenuation2 != 0.0f) flags |= 4;
    if (type == Spot) {
        thetaDot = std::cos(theta);
        phiDot = std::cos(phi);
        const float difference = thetaDot - phiDot;
        oneOverThetaDotMinusPhiDot = difference <= 1.0e-10f ? 1.0f : 1.0f / difference;
    } else if (type == Directional) {
        position = {direction.x * 2000000.0f, direction.y * 2000000.0f, direction.z * 2000000.0f};
    }
    rangeSquared = range * range;
}
} // namespace aw::csgo::sdk
