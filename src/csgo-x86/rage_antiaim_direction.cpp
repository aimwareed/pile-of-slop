#include "rage_antiaim.hpp"
#include "common_ui.hpp"
#include "rage_aimbot.hpp"
#include "tracebullet.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"

namespace aw::csgo::mod::impl {
namespace {
Vector3 difference(const Vector3& end, const Vector3& start) {
    return {end.x - start.x, end.y - start.y, end.z - start.z};
}
Vector3 offset(const Vector3& position, const Vector3& direction, float scale) {
    return {position.x + direction.x * scale, position.y + direction.y * scale, position.z + direction.z * scale};
}
}

bool RageAntiAim::AttackerShootPosition(sdk::CSPlayer* attacker, Vector3& position) {
    const auto& origin = attacker->vtable->getAbsOrigin(attacker);
    const auto eyes = attacker->ReplicateViewOffset();
    position = {origin.x + eyes.x, origin.y + eyes.y, origin.z + eyes.z};
    return true;
}

bool RageAntiAim::FindAtTarget(LocalPostMove& move, sdk::CSPlayer** target) {
    *target = nullptr;
    float best = -1;
    auto& aim = static_cast<RageAimbot*>(g_ragebot)->targeting;
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* player = sdk::GetCSPlayer(index);
        if (!player || !aim.IsValidTarget(player, false)) continue;
        const auto& origin = player->vtable->getAbsOrigin(player);
        const float score = difference(origin, move.eyePosition).Normalized().Dot(move.inputAngles.Forward());
        if (score > best) {
            best = score;
            *target = player;
        }
    }
    return *target != nullptr;
}

bool RageAntiAim::AutoDirToTargets(LocalPostMove& move) {
    if (!g_menuRageAntiAim->atTargets->GetValue()) return false;
    auto* channel = sdk::GetNetChan();
    const float lead = channel ? 2 * channel->vtable->getLatency(channel, 0) : 0;
    const auto forward = move.inputAngles.Forward();
    float best = -1, yaw = 0;
    bool found = false;
    auto& aim = static_cast<RageAimbot*>(g_ragebot)->targeting;
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* player = sdk::GetCSPlayer(index);
        if (!aim.IsValidTarget(player, false)) continue;
        const auto& origin = player->vtable->getAbsOrigin(player);
        const auto& velocity = player->Property<Vector3>(player->__offset_GetVelocity());
        auto eyes = offset(origin, velocity, lead);
        eyes.z += 64;
        const auto direction = difference(eyes, move.eyePosition);
        const float score = forward.Dot(direction.Normalized());
        if (score > best) {
            best = score;
            yaw = direction.YawAngle();
            found = true;
        }
    }
    if (found) move.command->viewAngles.yaw = yaw;
    return found;
}

bool RageAntiAim::ProcessTraceWall(TraceWall& result, sdk::CSPlayer* attacker, Vector3,
                                   Vector3 direction, HideDirection side) {
    TraceBullet bullet;
    if (!bullet.Init(attacker)) return false;
    auto* player = sdk::GetLocalPlayer();
    const auto& origin = player->vtable->getAbsOrigin(player);
    const auto& eyes = player->Property<Vector3>(sdk::BasePlayer::__prop_GetViewOffset);
    result.end = {origin.x + eyes.x, origin.y + eyes.y, origin.z + eyes.z};
    if (side == HideDirection::Left || side == HideDirection::Right)
        result.end = offset(result.end, direction.Right(), side == HideDirection::Left ? -10.0f : 10.0f);
    result.start = offset(result.end, direction, 64.0f);
    auto* trace = sdk::EngineTrace::Get();
    result.reached = !trace->vtable->getPointContentsWorldOnly(trace, result.start, 0x600400b) &&
                     bullet.Process(result.start, result.end, 5);
    result.damage = result.reached ? static_cast<int>(bullet.damage) : 0;
    result.side = side;
    return true;
}

bool RageAntiAim::AutoDirToWalls(LocalPostMove& move, HideDirection& side) {
    if (!g_menuRageAntiAim->atEdges->GetValue()) return false;
    auto* player = sdk::GetLocalPlayer();
    auto* bounds = player->vtable->getCollideable(player);
    auto mins = bounds->vtable->mins(bounds);
    auto maxs = bounds->vtable->maxs(bounds);
    mins = {mins.x - 64, mins.y - 64, -8};
    maxs = {maxs.x + 64, maxs.y + 64, 8};
    sdk::TraceFilterWorldAndPropsOnly filter;
    if (!sdk::TraceHull(move.eyePosition, move.eyePosition, mins, maxs, 1, &filter).startSolid) return false;

    sdk::CSPlayer* attacker;
    Vector3 eyes;
    if (!FindAtTarget(move, &attacker) || !AttackerShootPosition(attacker, eyes)) return false;
    const auto direction = difference(eyes, move.eyePosition).Normalized();
    TraceWall left, right, forward;
    if (!ProcessTraceWall(left, attacker, eyes, direction, HideDirection::Left) ||
        !ProcessTraceWall(right, attacker, eyes, direction, HideDirection::Right) ||
        !ProcessTraceWall(forward, attacker, eyes, direction, HideDirection::Forward)) return false;
    if ((!left.reached && !right.reached && !forward.reached) || left.damage == right.damage) return false;
    side = left.damage < right.damage ? left.side : right.side;
    move.command->viewAngles.yaw = Vector3{direction.x, direction.y, 0}.Normalized().YawAngle();
    return true;
}
}
