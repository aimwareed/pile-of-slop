#include "matrix2x3.hpp"
#include "vector2.hpp"
#include "sincos.hpp"

namespace aw {

const Matrix2x3 Matrix2x3::Identity = []() {
    Matrix2x3 id{};
    id.m[0][0] = 1.0f;
    id.m[1][1] = 1.0f;
    return id;
}();

Matrix2x3::Matrix2x3(const Vector2& translation, float angleRadians) {
    float s, c;
    SinCos(angleRadians, &s, &c);
    m[0][0] = c;
    m[0][1] = s;
    m[0][2] = translation.x;
    m[1][0] = -s;
    m[1][1] = c;
    m[1][2] = translation.y;
}

} // namespace aw
