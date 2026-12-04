#pragma once
#include "../aw-core-x86/vector3.hpp"

namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::mod {
class AimbotBase;
enum class HideDirection { None, Forward, Left, Right };

class TraceHideDirection {
public:
    TraceHideDirection(sdk::CSPlayer*, const Vector3& origin);
    HideDirection CalcHideDirection(const Vector3& direction, float* yaw);
    HideDirection CalcHideDirection(AimbotBase*, float* yaw);
protected:
    bool CalcBulletHide(AimbotBase*, Vector3* direction);
    sdk::CSPlayer* player;
    Vector3 origin;
};
}
