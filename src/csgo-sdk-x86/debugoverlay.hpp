#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {
struct Color { unsigned char r, g, b, a; };
extern void (__cdecl *ConColorMsg)(const Color&, const char*, ...);
class DebugOverlay {
public:
    struct VTable {
        void* slot0;
        void (__thiscall *addBox)(DebugOverlay*, const Vector3&, const Vector3&, const Vector3&, const EulerAngles&,
                                  int, int, int, int, float);
        void* slots2to4[3];
        void (__thiscall *addLine)(DebugOverlay*, const Vector3&, const Vector3&, int, int, int, bool, float);
        void* slots6to22[17];
        void (__thiscall *addCapsule)(DebugOverlay*, const Vector3&, const Vector3&, const float&,
                                      int, int, int, int, float, bool, bool);
    };
    const VTable* vtable;
    static DebugOverlay* Get();
    static DebugOverlay* GetDynamic();
    static DebugOverlay* s_ptr;
};
}
