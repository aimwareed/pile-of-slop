#include "sincos.hpp"

#if !defined(_M_IX86) && !defined(__i386__)
#include <cmath>
#endif

namespace aw {

void SinCos(float radians, float* outSin, float* outCos) {
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        fld radians
        fsincos
        mov eax, outCos
        fstp dword ptr [eax]
        mov eax, outSin
        fstp dword ptr [eax]
    }
#elif defined(__i386__)
    __asm__ volatile ("flds %2\n\tfsincos\n\tfstps %0\n\tfstps %1"
                      : "=m" (*outCos), "=m" (*outSin) : "m" (radians) : "st", "st(1)");
#else
    *outCos = std::cos(radians);
    *outSin = std::sin(radians);
#endif
}

void SinCos2(float* radians, float* outSin, float* outCos) {
    SinCosMulti(radians, outSin, outCos, sizeof(float));
}

void SinCos3(float* radians, float* outSin, float* outCos) {
    SinCosMulti(radians, outSin, outCos, 2 * sizeof(float));
}

void SinCosMulti(float* radians, float* outSin, float* outCos, unsigned int lastByteOffset) {
    const unsigned int count = (lastByteOffset / sizeof(float)) + 1;
    for (unsigned int i = count; i-- > 0;) {
        SinCos(radians[i], &outSin[i], &outCos[i]);
    }
}

} // namespace aw
