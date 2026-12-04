#include "vector2.hpp"
#include "matrix2x3.hpp"

#include <cmath>

namespace aw {

void Vector2::Barycentric(Vector2 a, Vector2 b, Vector2 c, float& u, float& v, float& w) {
    const float v0x = b.x - a.x;
    const float v0y = b.y - a.y;
    const float v1x = c.x - a.x;
    const float v1y = c.y - a.y;
    const float v2x = x - a.x;
    const float v2y = y - a.y;

    const float d00 = v0x * v0x + v0y * v0y;
    const float d01 = v0x * v1x + v0y * v1y;
    const float d11 = v1x * v1x + v1y * v1y;
    const float d20 = v2x * v0x + v2y * v0y;
    const float d21 = v2x * v1x + v2y * v1y;

    const float invDenom = 1.0f / (d00 * d11 - d01 * d01);
    v = (d11 * d20 - d01 * d21) * invDenom;
    w = (d00 * d21 - d01 * d20) * invDenom;
    u = 1.0f - v - w;
}

float Vector2::Length() const {
    return std::sqrt(x * x + y * y);
}

Vector2 Vector2::Transform(const Matrix2x3& mat) const {
    return {
        x * mat.m[0][0] + y * mat.m[0][1] + mat.m[0][2],
        x * mat.m[1][0] + y * mat.m[1][1] + mat.m[1][2]
    };
}

} // namespace aw
