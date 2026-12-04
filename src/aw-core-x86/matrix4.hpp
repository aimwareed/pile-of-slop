#pragma once

namespace aw {

class Matrix4 {
public:
    float m[4][4] = {};

    Matrix4 Multiply(Matrix4& other);
    Matrix4 Transpose();
};

} // namespace aw
