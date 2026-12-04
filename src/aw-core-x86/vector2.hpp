#pragma once

namespace aw {

class Matrix2x3;

class Vector2 {
public:
    float x = 0.0f;
    float y = 0.0f;

    Vector2() = default;
    Vector2(float x_, float y_) : x(x_), y(y_) {}

    void Barycentric(Vector2 a, Vector2 b, Vector2 c, float& u, float& v, float& w);
    float Length() const;
    Vector2 Transform(const Matrix2x3& mat) const;
};

} // namespace aw
