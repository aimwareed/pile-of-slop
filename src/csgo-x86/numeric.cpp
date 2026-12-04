#include "numeric.hpp"

#include <cmath>
#include <limits>

namespace dt {

bool almost_equal(float a, float b, int ulp) {
    const float difference = std::abs(a - b);
    return difference <= std::abs(a + b) * std::numeric_limits<float>::epsilon() * ulp
        || difference < std::numeric_limits<float>::min();
}

// A caller can consume half of the smallest binary32 subnormal directly in ST(0).
#if defined(_MSC_VER) && defined(_M_IX86)
static constexpr float oneHalf = 0.5f;
__declspec(naked) float half(float value) {
    __asm {
        fld dword ptr [esp+4]
        fmul oneHalf
        ret
    }
}
#else
#if defined(__i386__) && defined(__GNUC__) && !defined(__clang__)
__attribute__((noinline, target("fpmath=387"), optimize("excess-precision=fast")))
#endif
float half(float value) {
    return value * 0.5f;
}
#endif

}
