#pragma once

#include <string>

namespace aw {

class Quaternion;
class Vector3;

class EulerAngles {
public:
    float pitch = 0.0f;
    float yaw = 0.0f;
    float roll = 0.0f;

    EulerAngles() = default;
    EulerAngles(float p, float y, float r) : pitch(p), yaw(y), roll(r) {}

    template <int Mode>
    float Diff(const EulerAngles& other);

    void Clamp();
    void Clear();
    Vector3 Forward() const;
    bool IsNan();
    bool IsNull();
    void Normalize();
    Quaternion Quat() const;
    Vector3 Right() const;
    std::string ToString() const;
    Vector3 Up() const;
    void Validate();
    void Vectors(Vector3* forward, Vector3* right, Vector3* up) const;
};

} // namespace aw
