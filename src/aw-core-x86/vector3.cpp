#include "vector3.hpp"
#include "angletype.hpp"
#include "eulerangles.hpp"
#include "matrix3x4.hpp"

#include <cfloat>
#include <cmath>
#include <fmt/core.h>

namespace aw {

EulerAngles Vector3::Angles(const Vector3& up) const {
    const Vector3 left = {
        y * up.z - z * up.y,
        up.x * z - x * up.z,
        x * up.y - up.x * y
    };
    const float invLeftLen = 1.0f / (std::sqrt(left.x * left.x + left.y * left.y + left.z * left.z) + FLT_MIN);
    const float lx = left.x * invLeftLen;
    const float ly = left.y * invLeftLen;
    const float lz = left.z * invLeftLen;

    const float xyDist = std::sqrt(x * x + y * y);
    EulerAngles out;
    if (!(xyDist > 0.001f)) {
        out.yaw = RadToDeg(detail::Atan2Float(-lx, ly));
        out.pitch = RadToDeg(detail::Atan2Float(-z, xyDist));
        out.roll = 0.0f;
    } else {
        out.yaw = RadToDeg(detail::Atan2Float(y, x));
        out.pitch = RadToDeg(detail::Atan2Float(-z, xyDist));
        const float upZ = ly * x - lx * y;
        out.roll = RadToDeg(detail::Atan2Float(lz, upZ));
    }
    return out;
}

EulerAngles Vector3::Angles() const {
    EulerAngles out;
    if (x == 0.0f && y == 0.0f) {
        out.yaw = 0.0f;
        out.pitch = (z > 0.0f) ? 270.0f : 90.0f;
        out.roll = 0.0f;
    } else {
        out.yaw = RadToDeg(detail::Atan2Float(y, x));
        out.pitch = RadToDeg(detail::Atan2Float(-z, std::sqrt(x * x + y * y)));
        out.roll = 0.0f;
    }
    return out;
}

Vector3 Vector3::Cross(const Vector3& other) const {
    return {
        y * other.z - z * other.y,
        z * other.x - x * other.z,
        x * other.y - y * other.x
    };
}

// The x86 entry returns the accumulator in ST(0). Callers can multiply it
// again before rounding to float, as in sdk::ClipVelocity.
#if defined(_MSC_VER) && defined(_M_IX86)
static __declspec(naked) float __fastcall dotX87(const Vector3* left, const Vector3* right) {
    __asm {
        fld dword ptr [edx+4]
        fmul dword ptr [ecx+4]
        fld dword ptr [edx]
        fmul dword ptr [ecx]
        faddp st(1), st
        fld dword ptr [edx+8]
        fmul dword ptr [ecx+8]
        faddp st(1), st
        ret
    }
}
#elif defined(__i386__) && defined(__GNUC__)
static __attribute__((naked, fastcall)) float dotX87(const Vector3* left, const Vector3* right) {
    __asm__("flds 4(%edx)\n\tfmuls 4(%ecx)\n\t"
            "flds (%edx)\n\tfmuls (%ecx)\n\tfaddp\n\t"
            "flds 8(%edx)\n\tfmuls 8(%ecx)\n\tfaddp\n\tret");
}
#endif

float Vector3::Dot(const Vector3& other) const {
#if defined(_M_IX86) || defined(__i386__)
    return dotX87(this, &other);
#else
    return static_cast<float>(static_cast<long double>(y) * other.y + static_cast<long double>(x) * other.x
                            + static_cast<long double>(z) * other.z);
#endif
}

// Velocity clipping multiplies the ST(0) accumulator before the first store to float.
#if defined(__i386__) && defined(__GNUC__) && !defined(__clang__)
__attribute__((noinline, target("fpmath=387"), optimize("excess-precision=fast")))
#endif
float detail::ScaledDot(const Vector3& left, const Vector3& right, float scale) {
#if defined(_MSC_VER) && defined(_M_IX86)
    const Vector3* leftPtr = &left;
    const Vector3* rightPtr = &right;
    __asm {
        mov ecx, leftPtr
        mov edx, rightPtr
        call dotX87
        fmul scale
        fstp scale
    }
    return scale;
#elif defined(__i386__) && defined(__GNUC__)
    volatile float rounded = dotX87(&left, &right) * scale;
    return rounded;
#else
    const long double dot = static_cast<long double>(left.y) * right.y + static_cast<long double>(left.x) * right.x
                          + static_cast<long double>(left.z) * right.z;
    return static_cast<float>(dot * scale);
#endif
}

float Vector3::Length2D() const {
    return std::sqrt(x * x + y * y);
}

float Vector3::Length() const {
    return std::sqrt(x * x + y * y + z * z);
}

float Vector3::LengthSqr2D() const {
    return x * x + y * y;
}

float Vector3::LengthSqr() const {
    return x * x + y * y + z * z;
}

float Vector3::Normalize() {
    const float len = std::sqrt(x * x + y * y + z * z);
    const float inv = 1.0f / (len + FLT_MIN);
    x *= inv;
    y *= inv;
    z *= inv;
    return len;
}

Vector3 Vector3::Normalized() const {
    Vector3 copy = *this;
    const float denom = std::sqrt(copy.x * copy.x + copy.y * copy.y + copy.z * copy.z) + FLT_MIN;
    const float inv = 1.0f / denom;
    copy.x *= inv;
    copy.y *= inv;
    copy.z *= inv;
    return copy;
}

Vector3 Vector3::Right() const {
    if (x == 0.0f && y == 0.0f) {
        return {0.0f, -1.0f, 0.0f};
    }
    return Vector3(y, -x, 0.0f).Normalized();
}

std::string Vector3::ToString() const {
    return fmt::format("( {}, {}, {} )", x, y, z);
}

Vector3 Vector3::Transform(const Matrix3x4& mat) const {
    return {
        (y * mat.m[0][1] + x * mat.m[0][0]) + (z * mat.m[0][2] + mat.m[0][3]),
        (y * mat.m[1][1] + x * mat.m[1][0]) + (z * mat.m[1][2] + mat.m[1][3]),
        (y * mat.m[2][1] + x * mat.m[2][0]) + (z * mat.m[2][2] + mat.m[2][3])
    };
}

Vector3 Vector3::Up() const {
    if (x == 0.0f && y == 0.0f) {
        return {-z, 0.0f, 0.0f};
    }
    const float inv2D = 1.0f / (std::sqrt(y * y + x * x) + FLT_MIN);
    const float nx = -x * inv2D;
    const float ny = y * inv2D;
    return Vector3(nx * z, -(ny * z), ny * y - nx * x).Normalized();
}

void Vector3::Vectors(Vector3& right, Vector3& up) const {
    if (x == 0.0f && y == 0.0f) {
        right = {0.0f, -1.0f, 0.0f};
        up = {-z, 0.0f, 0.0f};
        return;
    }
    const float inv2D = 1.0f / (std::sqrt(x * x + y * y) + FLT_MIN);
    right = {y * inv2D, -x * inv2D, 0.0f};

    const float ux = z * right.y;
    const float uy = -(z * right.x);
    const float uz = right.x * y - right.y * x;
    const float invUp = 1.0f / (std::sqrt(ux * ux + uy * uy + uz * uz) + FLT_MIN);
    up = {ux * invUp, uy * invUp, uz * invUp};
}

float Vector3::YawAngle() const {
    return RadToDeg(detail::Atan2Float(y, x));
}

void CalcAABBCorners(const Vector3& mins, const Vector3& maxs, Vector3* const outCorners) {
    outCorners[0] = {mins.x, mins.y, mins.z};
    outCorners[1] = {maxs.x, mins.y, mins.z};
    outCorners[2] = {maxs.x, maxs.y, mins.z};
    outCorners[3] = {mins.x, maxs.y, mins.z};
    outCorners[4] = {mins.x, mins.y, maxs.z};
    outCorners[5] = {maxs.x, mins.y, maxs.z};
    outCorners[6] = {maxs.x, maxs.y, maxs.z};
    outCorners[7] = {mins.x, maxs.y, maxs.z};
}

void CalcClosestPointOnAABB(const Vector3& mins, const Vector3& maxs, const Vector3& point, Vector3& outClosest) {
    const auto closest = [](float low, float high, float value) {
        if (high < value) return high;
        return value < low ? low : value;
    };
    outClosest.x = closest(mins.x, maxs.x, point.x);
    outClosest.y = closest(mins.y, maxs.y, point.y);
    outClosest.z = closest(mins.z, maxs.z, point.z);
}

float DistanceSegmentToSegment(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1, float eps) {
    return std::sqrt(DistanceSegmentToSegmentSqr(a0, a1, b0, b1, eps));
}

float DistanceSegmentToSegmentSqr(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1, float eps) {
    const Vector3 u = {a1.x - a0.x, a1.y - a0.y, a1.z - a0.z};
    const Vector3 v = {b1.x - b0.x, b1.y - b0.y, b1.z - b0.z};
    const Vector3 w = {a0.x - b0.x, a0.y - b0.y, a0.z - b0.z};

    // Here the original computes each dot product directly in single precision.
    const auto dot = [](const Vector3& lhs, const Vector3& rhs) {
        return (lhs.y * rhs.y + lhs.x * rhs.x) + lhs.z * rhs.z;
    };
    const float a = dot(u, u);
    const float b = dot(u, v);
    const float c = dot(v, v);
    const float d = dot(u, w);
    const float e = dot(v, w);
    const float D = a * c - b * b;

    float sc = 0.0f, sN = 0.0f, sD = D;
    float tc = 0.0f, tN = 0.0f, tD = D;

    if (D < eps) {
        sN = 0.0f;
        sD = 1.0f;
        tN = e;
        tD = c;
    } else {
        sN = b * e - c * d;
        tN = a * e - b * d;
        if (sN < 0.0f) {
            sN = 0.0f;
            tN = e;
            tD = c;
        } else if (sN > sD) {
            sN = sD;
            tN = e + b;
            tD = c;
        }
    }

    if (tN < 0.0f) {
        tN = 0.0f;
        if (-d < 0.0f) {
            sN = 0.0f;
        } else if (-d > a) {
            sN = sD;
        } else {
            sN = -d;
            sD = a;
        }
    } else if (tN > tD) {
        tN = tD;
        if ((-d + b) < 0.0f) {
            sN = 0.0f;
        } else if ((-d + b) > a) {
            sN = sD;
        } else {
            sN = -d + b;
            sD = a;
        }
    }

    sc = (std::fabs(sN) < eps) ? 0.0f : (sN / sD);
    tc = (std::fabs(tN) < eps) ? 0.0f : (tN / tD);

    const float dx = w.x + sc * u.x - tc * v.x;
    const float dy = w.y + sc * u.y - tc * v.y;
    const float dz = w.z + sc * u.z - tc * v.z;
    return dx * dx + dy * dy + dz * dz;
}

float DistanceToRay(const Vector3& point, const Vector3& rayStart, const Vector3& rayEnd, float* outDistAlongRay, Vector3* outClosest) {
    const Vector3 delta = {rayEnd.x - rayStart.x, rayEnd.y - rayStart.y, rayEnd.z - rayStart.z};
    const float len = delta.Length();
    const float invLen = 1.0f / (len + FLT_MIN);
    const Vector3 dir = {delta.x * invLen, delta.y * invLen, delta.z * invLen};

    const float t = (point.x - rayStart.x) * dir.x
                  + (point.y - rayStart.y) * dir.y
                  + (point.z - rayStart.z) * dir.z;
    if (outDistAlongRay) {
        *outDistAlongRay = t;
    }

    if (t < 0.0f) {
        if (outClosest) {
            *outClosest = rayStart;
        }
        const float dx = point.x - rayStart.x;
        const float dy = point.y - rayStart.y;
        const float dz = point.z - rayStart.z;
        return -std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    if (t > len) {
        if (outClosest) {
            *outClosest = rayEnd;
        }
        const float dx = point.x - rayEnd.x;
        const float dy = point.y - rayEnd.y;
        const float dz = point.z - rayEnd.z;
        return -std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    const Vector3 closest = {rayStart.x + dir.x * t, rayStart.y + dir.y * t, rayStart.z + dir.z * t};
    if (outClosest) {
        *outClosest = closest;
    }
    const float dx = point.x - closest.x;
    const float dy = point.y - closest.y;
    const float dz = point.z - closest.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

bool IsLineIntersectingAABB(const Vector3& start, const Vector3& end, const Vector3& mins, const Vector3& maxs) {
    const Vector3 delta = {end.x - start.x, end.y - start.y, end.z - start.z};
    const float len = delta.Length();
    const float invLen = 1.0f / (len + FLT_MIN);
    const float invDirX = 1.0f / (delta.x * invLen);
    const float invDirY = 1.0f / (delta.y * invLen);
    const float invDirZ = 1.0f / (delta.z * invLen);

    const float t1 = (mins.x - start.x) * invDirX;
    const float t2 = (maxs.x - start.x) * invDirX;
    const float t3 = (mins.y - start.y) * invDirY;
    const float t4 = (maxs.y - start.y) * invDirY;
    const float t5 = (mins.z - start.z) * invDirZ;
    const float t6 = (maxs.z - start.z) * invDirZ;

    // MINSS and MAXSS select their second input when the comparison is unordered.
    const auto minimum = [](float a, float b) { return a < b ? a : b; };
    const auto maximum = [](float a, float b) { return a > b ? a : b; };
    const float tmin = maximum(maximum(minimum(t4, t3), minimum(t2, t1)), minimum(t6, t5));
    const float tmax = minimum(minimum(maximum(t4, t3), maximum(t2, t1)), maximum(t6, t5));

    return !(tmax < 0.0f || tmin > tmax || tmin > len);
}

} // namespace aw
