#pragma once

#include <cmath>

namespace aw {

constexpr float kPi = 3.14159265358979323846f;
constexpr float kDegToRad = 0.017453294f;
constexpr float kRadToDeg = 57.295776f;

namespace detail {

// The angle methods round FPATAN to binary32 before converting to degrees.
inline float Atan2Float(float y, float x) {
#if defined(_MSC_VER) && defined(_M_IX86)
    float radians;
    __asm {
        fld y
        fld x
        fpatan
        fstp radians
    }
    return radians;
#elif defined(__i386__) && defined(__GNUC__)
    float radians;
    __asm__("flds %1\n\tflds %2\n\tfpatan\n\tfstps %0"
            : "=m"(radians) : "m"(y), "m"(x) : "st", "st(1)");
    return radians;
#else
    return std::atan2(y, x);
#endif
}

} // namespace detail

template <typename T>
inline T DegToRad(T deg) {
    return deg * static_cast<T>(kDegToRad);
}

template <typename T>
inline T RadToDeg(T rad) {
    return rad * static_cast<T>(kRadToDeg);
}

#if (defined(_MSC_VER) && defined(_M_IX86)) || (defined(__i386__) && defined(__GNUC__) && !defined(__clang__))
template <> float DegToRad(float deg);
template <> float RadToDeg(float rad);
#endif

template <typename T>
inline T AngleNormalize(T angle) {
    float res = std::fmod(static_cast<float>(angle), 360.0f);
    if (res > 180.0f) {
        res -= 360.0f;
    }
    if (res < -180.0f) {
        res += 360.0f;
    }
    return static_cast<T>(res);
}

template <typename T>
inline T AngleDiff(T a, T b) {
    float diff = std::fmod(static_cast<float>(a - b), 360.0f);
    if (a <= b) {
        if (diff <= -180.0f) {
            return static_cast<T>(diff + 360.0f);
        }
    } else if (diff >= 180.0f) {
        return static_cast<T>(diff - 360.0f);
    }
    return static_cast<T>(diff);
}

template <typename T>
inline T RadiansDiff(T a, T b) {
    constexpr float kTwoPi = 6.2831855f;
    float diff = std::fmod(static_cast<float>(a - b), kTwoPi);
    if (a <= b) {
        if (diff <= -kPi) {
            return static_cast<T>(diff + kTwoPi);
        }
    } else if (diff >= kPi) {
        return static_cast<T>(diff - kTwoPi);
    }
    return static_cast<T>(diff);
}

} // namespace aw
