#include "../aw-core-x86/sincos.hpp"

#include <float.h>

namespace {

template <typename T>
short classify(T value, T minimumNormal, T maximumFinite) {
    if (value != value) return 2;
    const T magnitude = value < 0 ? -value : value;
    if (magnitude > maximumFinite) return 1;
    if (magnitude >= minimumNormal) return -1;
    return magnitude == 0 ? 0 : -2;
}

} // namespace

extern "C" {
short _dclass(double value) { return classify(value, DBL_MIN, DBL_MAX); }
short _fdclass(float value) { return classify(value, FLT_MIN, FLT_MAX); }
// The mapped Win32 CRT passes long double in the same eight bytes as double.
short _ldclass(double value) { return classify(value, DBL_MIN, DBL_MAX); }
int _dsign(double value) { return value < 0.0; }
}

// MSVC's floating-point linker marker is in the original zero-initialized data.
extern "C" {
int _fltused;
}

#if defined(_M_IX86) || defined(__i386__)
#include <xmmintrin.h>

// These compiler helpers take their scalar arguments in XMM0 and XMM1.
#if defined(_MSC_VER)
extern "C" __m128 __cdecl __libm_sse2_sincosf_() {
    float radians;
    __asm movss radians, xmm0
#else
extern "C" __m128 __attribute__((sseregparm)) __libm_sse2_sincosf_(float radians) {
#endif
    float sine, cosine;
    aw::SinCos(radians, &sine, &cosine);
    return _mm_setr_ps(sine, cosine, 0.0f, 0.0f);
}

#if defined(_MSC_VER)
extern "C" __m128 __cdecl __libm_sse2_sincosf4_() {
    float first, second;
    __asm movss first, xmm0
    __asm movss second, xmm1
#else
extern "C" __m128 __attribute__((sseregparm)) __libm_sse2_sincosf4_(float first, float second) {
#endif
    float radians[] = {first, second};
    float sine[2], cosine[2];
    aw::SinCos2(radians, sine, cosine);
    return _mm_setr_ps(sine[0], cosine[0], sine[1], cosine[1]);
}
#endif
