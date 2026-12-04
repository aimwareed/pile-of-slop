#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::mod {
class ReplicatedMovement {
public:
    ReplicatedMovement(Vector3& origin, Vector3& velocity, Vector3& mins, Vector3& maxs);
    bool PredictTick(float forwardMove, float sideMove, const EulerAngles& view, bool jump);
    Vector3 origin, velocity, mins, maxs;
    bool grounded;
    float speed;
};
}
