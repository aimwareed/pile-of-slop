#pragma once

#include <string>

namespace aw {

class EulerAngles;
class Matrix3x4;

class Vector3 {
public:
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vector3() = default;
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}

    EulerAngles Angles() const;
    EulerAngles Angles(const Vector3& up) const;
    Vector3 Cross(const Vector3& other) const;
    float Dot(const Vector3& other) const;
    float Length() const;
    float Length2D() const;
    float LengthSqr() const;
    float LengthSqr2D() const;
    float Normalize();
    Vector3 Normalized() const;
    Vector3 Right() const;
    std::string ToString() const;
    Vector3 Transform(const Matrix3x4& mat) const;
    Vector3 Up() const;
    void Vectors(Vector3& right, Vector3& up) const;
    float YawAngle() const;
};

namespace detail {
float ScaledDot(const Vector3& left, const Vector3& right, float scale);
}

void CalcAABBCorners(const Vector3& mins, const Vector3& maxs, Vector3* const outCorners);
void CalcClosestPointOnAABB(const Vector3& mins, const Vector3& maxs, const Vector3& point, Vector3& outClosest);
float DistanceSegmentToSegment(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1, float eps);
float DistanceSegmentToSegmentSqr(const Vector3& a0, const Vector3& a1, const Vector3& b0, const Vector3& b1, float eps);
float DistanceToRay(const Vector3& point, const Vector3& rayStart, const Vector3& rayEnd, float* outDistAlongRay = nullptr, Vector3* outClosest = nullptr);
bool IsLineIntersectingAABB(const Vector3& start, const Vector3& end, const Vector3& mins, const Vector3& maxs);

} // namespace aw
