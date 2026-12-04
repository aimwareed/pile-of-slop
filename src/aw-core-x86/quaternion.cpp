#include "quaternion.hpp"
#include "matrix3x4.hpp"

#include <cmath>

namespace aw {

Matrix3x4 Quaternion::Matrix() const {
    Matrix3x4 out;
    const float xx = (x + x) * x;
    const float yy = (y + y) * y;
    const float zz = (z + z) * z;
    const float xy = (x + x) * y;
    const float xz = (x + x) * z;
    const float yz = (y + y) * z;
    const float w2 = w + w;

    out.m[0][0] = 1.0f - yy - zz;
    out.m[0][1] = xy - w2 * z;
    out.m[0][2] = xz + w2 * y;
    out.m[0][3] = 0.0f;

    out.m[1][0] = xy + w2 * z;
    out.m[1][1] = 1.0f - xx - zz;
    out.m[1][2] = yz - w2 * x;
    out.m[1][3] = 0.0f;

    out.m[2][0] = xz - w2 * y;
    out.m[2][1] = yz + w2 * x;
    out.m[2][2] = 1.0f - xx - yy;
    out.m[2][3] = 0.0f;
    return out;
}

float Quaternion::Normalize() {
    const float lenSqr = (w * w + z * z) + (x * x + y * y);
    if (!(lenSqr > 0.0f)) {
        return lenSqr;
    }
    const float len = std::sqrt(lenSqr);
    const float inv = 1.0f / len;
    x *= inv;
    y *= inv;
    z *= inv;
    w *= inv;
    return len;
}

} // namespace aw
