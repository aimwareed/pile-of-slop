#include "matrix3x4.hpp"
#include "angletype.hpp"
#include "eulerangles.hpp"
#include "quaternion.hpp"
#include "sincos.hpp"
#include "vector3.hpp"

#include <cmath>

namespace aw {

Matrix3x4::Matrix3x4(const EulerAngles& angles, const Vector3& origin) {
    const float rp = DegToRad(angles.pitch);
    const float ry = DegToRad(angles.yaw);
    const float rr = DegToRad(angles.roll);

    float sp, cp, sy, cy, sr, cr;
    SinCos(rp, &sp, &cp);
    SinCos(ry, &sy, &cy);
    SinCos(rr, &sr, &cr);

    m[0][0] = cp * cy;
    m[1][0] = cp * sy;
    m[2][0] = -sp;

    const float srCp = sr * cp;
    const float crCp = cr * cp;
    m[0][1] = (sr * cy) * sp - cr * sy;
    m[1][1] = (sr * sy) * sp + cr * cy;
    m[2][1] = srCp;

    m[0][2] = (cr * cy) * sp + sr * sy;
    m[1][2] = (cr * sy) * sp - sr * cy;
    m[2][2] = crCp;

    m[0][3] = origin.x;
    m[1][3] = origin.y;
    m[2][3] = origin.z;
}

Matrix3x4::Matrix3x4(const Quaternion& q, const Vector3& origin) {
    *this = q.Matrix();
    SetPosition(origin);
}

EulerAngles Matrix3x4::Angles() const {
    const float xy = std::sqrt(m[0][0] * m[0][0] + m[1][0] * m[1][0]);
    EulerAngles out;
    if (!(xy > 0.001f)) {
        out.yaw = RadToDeg(detail::Atan2Float(-m[0][1], m[1][1]));
        out.pitch = RadToDeg(detail::Atan2Float(-m[2][0], xy));
        out.roll = 0.0f;
    } else {
        out.yaw = RadToDeg(detail::Atan2Float(m[1][0], m[0][0]));
        out.pitch = RadToDeg(detail::Atan2Float(-m[2][0], xy));
        out.roll = RadToDeg(detail::Atan2Float(m[2][1], m[2][2]));
    }
    return out;
}

Matrix3x4 Matrix3x4::ConcatTransforms(const Matrix3x4& other) const {
    Matrix3x4 out;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            out.m[r][c] = m[0][c] * other.m[r][0] + m[1][c] * other.m[r][1] + m[2][c] * other.m[r][2];
        }
        out.m[r][3] = (m[0][3] * other.m[r][0] + m[1][3] * other.m[r][1])
                    + (m[2][3] * other.m[r][2] + other.m[r][3]);
    }
    return out;
}

Vector3 Matrix3x4::Forward() const {
    return {m[0][0], m[1][0], m[2][0]};
}

Vector3 Matrix3x4::GetColumn(int col) const {
    return {m[0][col], m[1][col], m[2][col]};
}

Matrix3x4 Matrix3x4::Multiply(const Matrix3x4& other) const {
    Matrix3x4 out;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            out.m[r][c] = m[r][0] * other.m[0][c] + m[r][1] * other.m[1][c] + m[r][2] * other.m[2][c];
        }
        out.m[r][3] = (m[r][0] * other.m[0][3] + m[r][1] * other.m[1][3])
                    + (m[r][2] * other.m[2][3] + m[r][3]);
    }
    return out;
}

Vector3 Matrix3x4::Position() const {
    return {m[0][3], m[1][3], m[2][3]};
}

Quaternion Matrix3x4::Quat() const {
    const float trace = (m[0][0] + m[1][1]) + (m[2][2] + 1.0f);
    Quaternion q;
    if (trace > 1.0000001f) {
        q.x = m[2][1] - m[1][2];
        q.y = m[0][2] - m[2][0];
        q.z = m[1][0] - m[0][1];
        q.w = trace;
    } else if (m[0][0] > m[1][1] && m[0][0] > m[2][2]) {
        q.x = m[0][0] + 1.0f - m[1][1] - m[2][2];
        q.y = m[1][0] + m[0][1];
        q.z = m[2][0] + m[0][2];
        q.w = m[2][1] - m[1][2];
    } else if (m[1][1] > m[2][2]) {
        q.x = m[0][1] + m[1][0];
        q.y = m[1][1] + 1.0f - m[0][0] - m[2][2];
        q.z = m[1][2] + m[2][1];
        q.w = m[0][2] - m[2][0];
    } else {
        q.x = m[0][2] + m[2][0];
        q.y = m[1][2] + m[2][1];
        q.z = m[2][2] + 1.0f - m[0][0] - m[1][1];
        q.w = m[1][0] - m[0][1];
    }
    q.Normalize();
    return q;
}

void Matrix3x4::SetColumn(int col, const Vector3& value) {
    m[0][col] = value.x;
    m[1][col] = value.y;
    m[2][col] = value.z;
}

void Matrix3x4::SetIdentityMatrix() {
    m[0][0] = 1.0f; m[0][1] = 0.0f; m[0][2] = 0.0f; m[0][3] = 0.0f;
    m[1][0] = 0.0f; m[1][1] = 1.0f; m[1][2] = 0.0f; m[1][3] = 0.0f;
    m[2][0] = 0.0f; m[2][1] = 0.0f; m[2][2] = 1.0f; m[2][3] = 0.0f;
}

void Matrix3x4::SetPosition(const Vector3& pos) {
    m[0][3] = pos.x;
    m[1][3] = pos.y;
    m[2][3] = pos.z;
}

} // namespace aw
