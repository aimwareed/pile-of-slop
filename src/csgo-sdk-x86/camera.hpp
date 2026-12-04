#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/matrix4.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk {
struct Camera {
    Vector3 origin;
    EulerAngles angles;
    float fov, aspect, nearPlane, farPlane, field40, field44;
};
void ComputeViewMatrix(Matrix4* out, const Camera& camera);
void ComputeProjectionMatrix(Matrix4* out, const Camera& camera, int width, int height);
}
