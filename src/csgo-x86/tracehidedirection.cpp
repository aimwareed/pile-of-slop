#include "tracehidedirection.hpp"
#include "aimbot_base.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <cmath>
#include <utility>
#include <vector>

namespace aw::csgo::mod {
const std::vector<std::pair<Vector2, Vector2>> TargetDirectionOffset{
    {{0, 0}, {0, 0}},
    {{1, 0}, {-1, 0}},
    {{-1, 0}, {1, 0}},
    {{1, 0}, {1, 0}},
    {{-1, 0}, {-1, 0}},
    {{0, 0}, {0, 1}}
};

TraceHideDirection::TraceHideDirection(sdk::CSPlayer* player, const Vector3& origin)
    : player(player), origin(origin) {}

bool TraceHideDirection::CalcBulletHide(AimbotBase* aim, Vector3* direction) {
    Vector3 sum;
    int count = 0;
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* target = sdk::GetCSPlayer(index);
        if (!aim->IsValidTarget(target, true)) continue;

        const Vector3& position = target->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
        const auto eyes = target->ReplicateViewOffset();
        const Vector3 end{position.x + eyes.x, position.y + eyes.y, position.z + eyes.z};
        Vector3 forward{end.x - origin.x, end.y - origin.y, end.z - origin.z};
        forward.Normalize();
        Vector3 right, up;
        forward.Vectors(right, up);
        const float speed = target->Property<Vector3>(target->__offset_GetVelocity()).Length2D();
        const float radius = std::fmin(speed * 0.5f + 32.0f, 64.0f);
        auto sample = [&](const Vector3& center, const Vector2& offset) -> Vector3 {
            return {center.x + (up.x * offset.y + right.x * offset.x) * radius,
                    center.y + (up.y * offset.y + right.y * offset.x) * radius,
                    center.z + (up.z * offset.y + right.z * offset.x) * radius};
        };
        sdk::TraceFilterWorldAndPropsOnly filter;
        for (const auto& [from, to] : TargetDirectionOffset) {
            sdk::Trace trace{};
            sdk::TraceLine(sample(origin, from), sample(end, to), 0x46004003, &filter, &trace);
            if (trace.DidHit()) continue;
            sum.x += forward.x;
            sum.y += forward.y;
            sum.z += forward.z;
            ++count;
            break;
        }
    }
    if (!count) return false;
    const float scale = 1.0f / count;
    *direction = {sum.x * scale, sum.y * scale, sum.z * scale};
    return true;
}

HideDirection TraceHideDirection::CalcHideDirection(const Vector3& direction, float* yaw) {
    Vector3 right, up;
    direction.Vectors(right, up);
    sdk::TraceFilterWorldAndPropsOnly filter;
    auto probe = [&](float side) {
        const Vector3 offset{side * right.x, side * right.y, side * right.z};
        const Vector3 start{origin.x + offset.x * 32, origin.y + offset.y * 32, origin.z + offset.z * 32};
        const Vector3 end{origin.x + (direction.x + offset.x) * 64,
                          origin.y + (direction.y + offset.y) * 64,
                          origin.z + (direction.z + offset.z) * 64};
        sdk::Trace trace{};
        sdk::TraceLine(start, end, 0x46004003, &filter, &trace);
        if (trace.startSolid) trace.fraction = 0;
        return trace;
    };

    const auto leftHit = probe(-1);
    const auto rightHit = probe(1);
    auto result = HideDirection::Forward;
    if (leftHit.DidHit() || rightHit.DidHit()) {
        if (rightHit.fraction > leftHit.fraction && direction.Dot(leftHit.plane.normal) < -0.5f)
            result = HideDirection::Left;
        else if (direction.Dot(rightHit.plane.normal) < -0.5f)
            result = HideDirection::Right;
    }
    if (yaw) *yaw = direction.YawAngle();
    return result;
}

HideDirection TraceHideDirection::CalcHideDirection(AimbotBase* aim, float* yaw) {
    Vector3 direction;
    return CalcBulletHide(aim, &direction) ? CalcHideDirection(direction, yaw) : HideDirection::None;
}
}
