#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
#include "../aw-core-x86/quaternion.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {

void AngleQuaternion(const EulerAngles& angles, Quaternion& out);
void AngleVectors(const EulerAngles& angles, Vector3* forward, Vector3* right, Vector3* up);
Vector3 Approach(Vector3 target, Vector3 value, float speed);
float Approach(float target, float value, float speed);
float ApproachAngle(float target, float value, float speed);
float Bias(float value, float amount);
float ClampCycle(float cycle);
void ClipVelocity(const Vector3& in, const Vector3& normal, Vector3& out, float overbounce);
Vector3 CrossProduct(const Vector3& a, const Vector3& b);
float DotProduct(const Vector3& a, const Vector3& b);
float Lerp(float t, float a, float b);
void MatrixAngles(const Matrix3x4& mat, Quaternion& rotation, Vector3& origin);
void MatrixGetColumn(const Matrix3x4& mat, int column, Vector3& out);
void MatrixSetColumn(const Vector3& value, int column, Matrix3x4& mat);
void PhysicsClipVelocity(const Vector3& in, const Vector3& normal, Vector3& out, float overbounce);
void QuaternionMatrix(const Quaternion& rotation, Matrix3x4& out);
float RemapValClamped(float value, float a, float b, float c, float d);
float SimpleSpline(float value);
float SimpleSplineRemapValClamped(float value, float a, float b, float c, float d);
float SrgbLinearToGamma(float value);
float smoothstep_bounds(float a, float b, float value);

}
