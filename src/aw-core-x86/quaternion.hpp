#pragma once

namespace aw {

class Matrix3x4;

class Quaternion {
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 1.0f;

    Quaternion() = default;
    Quaternion(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}

    Matrix3x4 Matrix() const;
    float Normalize();
};

} // namespace aw
