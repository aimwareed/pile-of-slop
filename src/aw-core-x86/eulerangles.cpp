#include "eulerangles.hpp"
#include "angletype.hpp"
#include "quaternion.hpp"
#include "sincos.hpp"
#include "vector3.hpp"

#include <algorithm>
#include <cmath>
#include <fmt/core.h>

namespace aw {

template <>
float EulerAngles::Diff<1>(const EulerAngles& other) {
    const float dp = AngleNormalize(other.pitch - pitch);
    const float dy = AngleNormalize(other.yaw - yaw);
    return std::sqrt(dp * dp + dy * dy);
}

void EulerAngles::Clamp() {
    // The upper bound is the first operand, so an unordered input selects it.
    pitch = std::min(89.0f, std::max(pitch, -89.0f));
    yaw = std::min(180.0f, std::max(yaw, -180.0f));
    roll = 0.0f;
}

void EulerAngles::Clear() {
    pitch = 0.0f;
    yaw = 0.0f;
    roll = 0.0f;
}

Vector3 EulerAngles::Forward() const {
    float rad[3] = {DegToRad(pitch), DegToRad(yaw), DegToRad(roll)};
    float s[3], c[3];
    SinCos3(rad, s, c);
    return {c[0] * c[1], c[0] * s[1], -s[0]};
}

bool EulerAngles::IsNan() {
    return pitch != pitch || yaw != yaw || roll != roll;
}

bool EulerAngles::IsNull() {
    return pitch == 0.0f && yaw == 0.0f && roll == 0.0f;
}

void EulerAngles::Normalize() {
    pitch = AngleNormalize(pitch);
    yaw = AngleNormalize(yaw);
    roll = AngleNormalize(roll);
}

Quaternion EulerAngles::Quat() const {
    float rad[3] = {DegToRad(pitch), DegToRad(yaw), DegToRad(roll)};
    float s[3], c[3];
    SinCos3(rad, s, c);
    const float sp = s[0], sy = s[1], sr = s[2];
    const float cp = c[0], cy = c[1], cr = c[2];
    return {
        cy * (cp * sr) - sy * (sp * cr),
        cy * (sp * cr) + sy * (cp * sr),
        sy * (cr * cp) - cy * (sp * sr),
        cy * (cr * cp) + sy * (sp * sr)
    };
}

Vector3 EulerAngles::Right() const {
    float rad[3] = {DegToRad(pitch), DegToRad(yaw), DegToRad(roll)};
    float s[3], c[3];
    SinCos3(rad, s, c);
    return {
        -s[2] * s[0] * c[1] + c[2] * s[1],
        -s[2] * s[0] * s[1] - c[2] * c[1],
        -s[2] * c[0]
    };
}

std::string EulerAngles::ToString() const {
    return fmt::format("( {}, {}, {} )", pitch, yaw, roll);
}

Vector3 EulerAngles::Up() const {
    float rad[3] = {DegToRad(pitch), DegToRad(yaw), DegToRad(roll)};
    float s[3], c[3];
    SinCos3(rad, s, c);
    return {
        c[2] * s[0] * c[1] + s[2] * s[1],
        c[2] * s[0] * s[1] - s[2] * c[1],
        c[2] * c[0]
    };
}

void EulerAngles::Validate() {
    if (pitch != pitch) pitch = 0.0f;
    if (yaw != yaw) yaw = 0.0f;
    if (roll != roll) roll = 0.0f;
}

void EulerAngles::Vectors(Vector3* forward, Vector3* right, Vector3* up) const {
    float rad[3] = {DegToRad(pitch), DegToRad(yaw), DegToRad(roll)};
    float s[3], c[3];
    SinCos3(rad, s, c);

    if (forward) {
        forward->x = c[0] * c[1];
        forward->y = c[0] * s[1];
        forward->z = -s[0];
    }
    if (right) {
        right->x = -s[2] * s[0] * c[1] + c[2] * s[1];
        right->y = -s[2] * s[0] * s[1] - c[2] * c[1];
        right->z = -s[2] * c[0];
    }
    if (up) {
        up->x = c[2] * s[0] * c[1] + s[2] * s[1];
        up->y = c[2] * s[0] * s[1] - s[2] * c[1];
        up->z = c[2] * c[0];
    }
}

} // namespace aw
