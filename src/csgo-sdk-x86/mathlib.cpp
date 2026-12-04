#include "mathlib.hpp"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

#if defined(_WIN32) && defined(__i386__) && !defined(_MSC_VER)
extern "C" float __attribute__((sseregparm)) __libm_sse2_logf(float);
extern "C" float __attribute__((sseregparm)) __libm_sse2_powf(float, float);
#elif defined(_MSC_VER) && defined(_M_IX86)
extern "C" void __cdecl __libm_sse2_logf();
extern "C" void __cdecl __libm_sse2_powf();
#endif

namespace aw::csgo::sdk {
namespace {

// The Win32 compiler helpers receive and return binary32 values in XMM registers.
#if defined(_MSC_VER) && defined(_M_IX86)
__declspec(noinline)
#endif
float logFloat(float value) {
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        movss xmm0, value
        call __libm_sse2_logf
        movss value, xmm0
    }
    return value;
#elif defined(_WIN32) && defined(__i386__)
    return __libm_sse2_logf(value);
#else
    return std::log(value);
#endif
}

#if defined(_MSC_VER) && defined(_M_IX86)
__declspec(noinline)
#endif
float powFloat(float value, float exponent) {
#if defined(_MSC_VER) && defined(_M_IX86)
    __asm {
        movss xmm0, value
        movss xmm1, exponent
        call __libm_sse2_powf
        movss value, xmm0
    }
    return value;
#elif defined(_WIN32) && defined(__i386__)
    return __libm_sse2_powf(value, exponent);
#else
    return std::pow(value, exponent);
#endif
}

float clampUnit(float value) {
    // The two ordered comparisons also map an unordered result to the upper bound.
    if (!(value <= 1.0f)) return 1.0f;
    return value >= 0.0f ? value : 0.0f;
}

std::int32_t truncateInt32(float value) {
    // cvttss2si returns the indefinite integer on NaN or overflow.
    if (!(value >= -2147483648.0f && value < 2147483648.0f)) {
        return std::numeric_limits<std::int32_t>::min();
    }
    return static_cast<std::int32_t>(value);
}

float quantizeAngle(float angle) {
    const auto steps = truncateInt32(angle * (65536.0f / 360.0f));
    return static_cast<std::uint16_t>(steps) * (360.0f / 65536.0f);
}

Vector3 subtractAlongNormal(const Vector3& in, const Vector3& normal, float distance) {
    return {in.x - distance * normal.x, in.y - distance * normal.y, in.z - distance * normal.z};
}

}

void AngleQuaternion(const EulerAngles& angles, Quaternion& out) { out = angles.Quat(); }

void AngleVectors(const EulerAngles& angles, Vector3* forward, Vector3* right, Vector3* up) {
    angles.Vectors(forward, right, up);
}

Vector3 Approach(Vector3 target, Vector3 value, float speed) {
    const Vector3 delta(target.x - value.x, target.y - value.y, target.z - value.z);
    const float distance = delta.Length();
    if (distance > speed) {
        const Vector3 direction = delta.Normalized();
        return {value.x + direction.x * speed, value.y + direction.y * speed, value.z + direction.z * speed};
    }
    return target;
}

float Approach(float target, float value, float speed) {
    const float delta = target - value;
    if (delta > speed) return value + speed;
    if (delta < -speed) return value - speed;
    return target;
}

float ApproachAngle(float target, float value, float speed) {
    target = quantizeAngle(target);
    value = quantizeAngle(value);
    float delta = target - value;
    if (delta < -180.0f) delta += 360.0f;
    if (delta > 180.0f) delta -= 360.0f;
    speed = std::abs(speed);
    if (delta > speed) return value + speed;
    if (delta < -speed) return value - speed;
    return target;
}

float Bias(float value, float amount) {
    // lastAmt stays at its initial -1 in the executable. That argument reuses
    // the exponent from the preceding call (initially zero in .bss).
    static std::atomic<float> lastExponent{};
    if (amount == -1.0f) return powFloat(value, lastExponent.load(std::memory_order_relaxed));
    const float exponent = logFloat(amount) * -1.4427f;
    lastExponent.store(exponent, std::memory_order_relaxed);
    return powFloat(value, exponent);
}

float ClampCycle(float cycle) {
    const float fraction = cycle - static_cast<float>(truncateInt32(cycle));
    if (fraction < 0.0f) return fraction + 1.0f;
    if (fraction > 1.0f) return fraction - 1.0f;
    return fraction;
}

void ClipVelocity(const Vector3& in, const Vector3& normal, Vector3& out, float overbounce) {
    out = subtractAlongNormal(in, normal, aw::detail::ScaledDot(in, normal, overbounce));
    const float residual = out.Dot(normal);
    if (residual < 0.0f) out = subtractAlongNormal(out, normal, residual);
}

Vector3 CrossProduct(const Vector3& a, const Vector3& b) { return a.Cross(b); }
float DotProduct(const Vector3& a, const Vector3& b) { return a.Dot(b); }
float Lerp(float t, float a, float b) { return (b - a) * t + a; }

void MatrixAngles(const Matrix3x4& mat, Quaternion& rotation, Vector3& origin) {
    rotation = mat.Quat();
    origin = mat.GetColumn(3);
}

void MatrixGetColumn(const Matrix3x4& mat, int column, Vector3& out) { out = mat.GetColumn(column); }
void MatrixSetColumn(const Vector3& value, int column, Matrix3x4& mat) { mat.SetColumn(column, value); }

void PhysicsClipVelocity(const Vector3& in, const Vector3& normal, Vector3& out, float overbounce) {
    out = subtractAlongNormal(in, normal, aw::detail::ScaledDot(in, normal, overbounce));
    if (std::abs(out.x) < 0.1f) out.x = 0.0f;
    if (std::abs(out.y) < 0.1f) out.y = 0.0f;
    if (std::abs(out.z) < 0.1f) out.z = 0.0f;
}

void QuaternionMatrix(const Quaternion& rotation, Matrix3x4& out) { out = rotation.Matrix(); }

float RemapValClamped(float value, float a, float b, float c, float d) {
    if (a == b) return value >= b ? d : c;
    return Lerp(clampUnit((value - a) / (b - a)), c, d);
}

float SimpleSpline(float value) {
    const float square = value * value;
    return square * 3.0f - (square + square) * value;
}

float SimpleSplineRemapValClamped(float value, float a, float b, float c, float d) {
    if (a == b) return value >= b ? d : c;
    return Lerp(SimpleSpline(clampUnit((value - a) / (b - a))), c, d);
}

float SrgbLinearToGamma(float value) {
    value = clampUnit(value);
    if (value <= 0.0031308f) return 12.92f * value;
    return 1.055f * powFloat(value, 1.0f / 2.4f) - 0.055f;
}

float smoothstep_bounds(float a, float b, float value) {
    const float t = clampUnit((value - a) / (b - a));
    return (3.0f - (t + t)) * (t * t);
}

}
