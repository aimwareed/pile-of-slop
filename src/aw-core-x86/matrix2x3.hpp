#pragma once

namespace aw {

class Vector2;

class Matrix2x3 {
public:
    float m[2][3] = {};

    Matrix2x3() = default;
    Matrix2x3(const Vector2& translation, float angleRadians);

    static const Matrix2x3 Identity;
};

} // namespace aw
