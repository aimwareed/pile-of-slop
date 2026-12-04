#pragma once

namespace aw {

class EulerAngles;
class Quaternion;
class Vector3;

class Matrix3x4 {
public:
    float m[3][4] = {};

    Matrix3x4() = default;
    Matrix3x4(const EulerAngles& angles, const Vector3& origin);
    Matrix3x4(const Quaternion& quat, const Vector3& origin);

    EulerAngles Angles() const;
    Matrix3x4 ConcatTransforms(const Matrix3x4& other) const;
    Vector3 Forward() const;
    Vector3 GetColumn(int col) const;
    Matrix3x4 Multiply(const Matrix3x4& other) const;
    Vector3 Position() const;
    Quaternion Quat() const;
    void SetColumn(int col, const Vector3& value);
    void SetIdentityMatrix();
    void SetPosition(const Vector3& pos);
};

} // namespace aw
