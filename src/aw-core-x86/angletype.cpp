#include "angletype.hpp"

namespace aw {

template float AngleDiff(float, float);
template float AngleNormalize(float);
template float RadiansDiff(float, float);

// These two out-of-line entries return the x87 product directly in ST(0).
#if defined(_MSC_VER) && defined(_M_IX86)
template <> __declspec(naked) float DegToRad(float deg) {
    __asm {
        fld dword ptr [esp+4]
        fmul kDegToRad
        ret
    }
}

template <> __declspec(naked) float RadToDeg(float rad) {
    __asm {
        fld dword ptr [esp+4]
        fmul kRadToDeg
        ret
    }
}
#elif defined(__i386__) && defined(__GNUC__) && !defined(__clang__)
template <> __attribute__((noinline, target("fpmath=387"), optimize("excess-precision=fast")))
float DegToRad(float deg) {
    return deg * kDegToRad;
}

template <> __attribute__((noinline, target("fpmath=387"), optimize("excess-precision=fast")))
float RadToDeg(float rad) {
    return rad * kRadToDeg;
}
#else
template float DegToRad(float);
template float RadToDeg(float);
#endif

} // namespace aw
