#include "replicated_movement.hpp"
#include "replicated_record.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <cmath>

namespace aw::csgo::mod {
namespace {
Vector3 advance(const Vector3& start, const Vector3& velocity, float dt, float scale = 1) {
    return {start.x + (dt * velocity.x) * scale, start.y + (dt * velocity.y) * scale, start.z + (dt * velocity.z) * scale};
}
}
ReplicatedMovement::ReplicatedMovement(Vector3& start, Vector3& motion, Vector3& lo, Vector3& hi)
    : origin(start), velocity(motion), mins(lo), maxs(hi) {
    sdk::TraceFilterWorldAndPropsOnly filter;
    auto trace = sdk::TraceHull(origin, {origin.x, origin.y, origin.z - 2}, mins, maxs, 0x20010009, &filter);
    grounded = trace.DidHit() && trace.plane.normal.z > 0.7f;
    speed = std::min(velocity.Length(), 250.0f);
}
bool ReplicatedMovement::PredictTick(float forwardMove, float sideMove, const EulerAngles& view, bool jump) {
    Vector3 forward, right;
    view.Vectors(&forward, &right, nullptr);
    forward.z = right.z = 0;
    forward = forward.Normalized();
    right = right.Normalized();
    const float dt = sdk::GlobalVars::Client().interval_per_tick;
    Vector3 wish{forward.x * forwardMove + right.x * sideMove, forward.y * forwardMove + right.y * sideMove, 0};
    if (grounded && !jump) {
        wish = wish.Normalized();
        velocity = {speed * wish.x, speed * wish.y, 0};
    } else {
        const float wishSpeed = std::fmin(wish.Normalize(), 250.0f);
        const float add = std::fmin(wishSpeed, 30.0f) - velocity.Dot(wish);
        if (add > 0) {
            const float accel = std::fmin(sdk::sv_airaccelerate->SilentGetFloat() * wishSpeed * dt, add);
            velocity = advance(velocity, wish, accel);
        }
        if (grounded) {
            velocity.z = sdk::sv_jump_impulse->SilentGetFloat();
            grounded = false;
        } else {
            velocity.z -= sdk::sv_gravity->SilentGetFloat() * dt;
        }
    }
    if (velocity.z > 140) grounded = false;
    sdk::TraceFilterWorldAndPropsOnly filter;
    auto traceHull = [&](const Vector3& start, const Vector3& end) {
        return sdk::TraceHull(start, end, mins, maxs, 0x20010009, &filter);
    };
    const auto oldVelocity = velocity;
    auto trace = traceHull(origin, advance(origin, velocity, dt));
    if (trace.DidHit()) {
        if (trace.plane.normal.z >= 0.7f) grounded = true;
        sdk::ClipVelocity(oldVelocity, trace.plane.normal, velocity, 1);
        trace = traceHull(trace.end, advance(trace.end, velocity, dt, 1 - trace.fraction));
    }
    if (trace.DidHit() && trace.plane.normal.z >= 0.7f) grounded = true;
    if (grounded) {
        auto raised = trace.end;
        raised.z += sdk::sv_stepsize->SilentGetFloat();
        const auto step = traceHull(raised, advance(raised, oldVelocity, dt, 0.125f));
        auto down = step.end;
        down.z = trace.end.z - sdk::sv_stepsize->SilentGetFloat();
        auto landing = traceHull(step.end, down);
        if (landing.DidHit() && landing.plane.normal.z >= 0.7f) trace = landing;
    }
    if (trace.DidHit() && trace.plane.normal.z >= 0.7f) grounded = true;
    origin = trace.end;
    return trace.DidHit() && trace.plane.normal.z < 0.7f;
}
ReplicatedRecord* ReplicatedEnemyPlayer::PredictRecord(int ticks) {
    if (history.count < 2) return nullptr;
    const auto& newest = history.FromNewest(0);
    const unsigned samples = std::min(history.Size(), 5u);
    Vector3 motion;
    for (unsigned i = 0; i < samples; ++i) {
        motion.x += history.FromNewest(i).velocity.x;
        motion.y += history.FromNewest(i).velocity.y;
    }
    motion.x *= 1.0f / samples;
    motion.y *= 1.0f / samples;
    motion.z = newest.velocity.z;
    prediction.flags = newest.flags | 4;
    prediction.simulationTime = newest.simulationTime;
    prediction.serverTime = newest.serverTime;
    prediction.realTime = newest.realTime;
    prediction.origin = newest.origin;
    prediction.fields49188 = newest.fields49188;
    prediction.velocity = motion;
    prediction.playerFlags = newest.playerFlags;
    prediction.eyeAngles = newest.eyeAngles;
    prediction.duckAmount = newest.duckAmount;
    const EulerAngles direction{0, motion.YawAngle(), 0};
    const float speed = newest.velocity.Length2D();
    const bool jump = !(newest.playerFlags & history.FromNewest(1).playerFlags & 1);
    bones.locked = true;
    ReplicatedBoneStateBackup backup(&bones);
    predictedAnimation.CopyFrom(animation);
    ReplicatedMovement move(prediction.origin, prediction.velocity, bones.mins, bones.maxs);
    for (int i = 0; i < ticks; ++i) {
        move.PredictTick(speed, 0, direction, jump);
        bones.previousOrigin = bones.origin;
        bones.origin = move.origin;
        bones.previousVelocity = bones.velocity;
        bones.velocity = bones.estimatedVelocity = move.velocity;
        bones.simulationTime += sdk::GlobalVars::Client().interval_per_tick;
        if (move.grounded) {
            bones.ground = sdk::GetWorldEntityHandle();
            bones.flags |= 1;
        } else {
            bones.ground.Term();
            bones.flags &= ~1;
        }
        predictedAnimation.Update(eyeAngles.yaw, eyeAngles.pitch);
        bones.SetupBones_DispatchOnly(predictedAnimation.layers);
    }
    prediction.flags &= ~1;
    bones.SetupBones(bones.origin, modelAngles, eyeAngles, predictedAnimation.pose, predictedAnimation.layers,
                     prediction.matrices[0].data(), 0x300);
    if (prediction.flags & 2)
        bones.SetupBones(bones.origin, modelAngles, eyeAngles, predictedAnimation.pose, predictedAnimation.layers,
                         prediction.matrices[3].data(), 0xfff00);
    bones.locked = false;
    return &prediction;
}
}
