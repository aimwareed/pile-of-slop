#include "matrix4.hpp"

namespace aw {

Matrix4 Matrix4::Multiply(Matrix4& other) {
    Matrix4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            const float lo = m[r][0] * other.m[0][c] + m[r][1] * other.m[1][c];
            const float hi = m[r][3] * other.m[3][c] + m[r][2] * other.m[2][c];
            out.m[r][c] = hi + lo;
        }
    }
    return out;
}

Matrix4 Matrix4::Transpose() {
    Matrix4 out;
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            out.m[r][c] = m[c][r];
        }
    }
    return out;
}

} // namespace aw
