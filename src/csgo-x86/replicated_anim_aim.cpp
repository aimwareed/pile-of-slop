#include "replicated_animation.hpp"
#include "../aw-core-x86/format.hpp"

namespace aw::csgo::mod {
void ReplicatedAnimState::SetUpAimMatrix() {
    if (duckAmount <= 0 || duckAmount >= 1) {
        const bool scoped = state->scoped;
        const float step = deltaTime * (scoped ? 4.2f : 0.8f);
        auto update = [&](AimTransition& transition, bool active) {
            if (scoped) transition.invalidTime = transition.blendOut;
            if (active) {
                transition.invalidTime = 0;
                transition.validTime += deltaTime;
                if (transition.validTime >= transition.blendIn)
                    transition.blend = sdk::Approach(1, transition.blend, step);
            } else {
                transition.validTime = 0;
                transition.invalidTime += deltaTime;
                if (transition.invalidTime >= transition.blendOut)
                    transition.blend = sdk::Approach(0, transition.blend, step);
            }
        };
        update(standWalk, !scoped && state->walking && speedAsWalk > 0.7f && speedAsRun < 0.7f);
        update(standRun, !scoped && speedAsRun >= 0.7f);
        update(crouchWalk, !scoped && speedAsCrouch >= 0.5f);
    }

    float walk = standWalk.blend;
    float run = standRun.blend;
    float crouchedWalk = crouchWalk.blend;
    float idle = walk >= 1 ? 0.0f : 1.0f;
    float crouchedIdle = crouchedWalk >= 1 ? 0.0f : 1.0f;
    if (run >= 1) idle = walk = 0;
    if (duckAmount >= 1) idle = walk = run = 0;
    else if (duckAmount <= 0) crouchedIdle = crouchedWalk = 0;
    walk *= 1 - duckAmount;
    run *= 1 - duckAmount;
    crouchedWalk *= duckAmount;
    crouchedIdle *= duckAmount;
    if (crouchedIdle < 1 && crouchedWalk < 1 && walk < 1 && run < 1) idle = 1;

    using Pose = sdk::animstate_pose_param_idx_t;
    SetPoseMappingParameter(Pose(11), idle);
    SetPoseMappingParameter(Pose(14), walk);
    SetPoseMappingParameter(Pose(15), run);
    SetPoseMappingParameter(Pose(12), crouchedIdle);
    SetPoseMappingParameter(Pose(16), crouchedWalk);

    char name[64];
    FormatStringBufferN(name, "{}_aim", GetWeaponPrefix());
    const int aim = sdk::LookupSequence(state->model, name);
    if (auto* layer = layers.GetOverlay(sdk::AimMatrix, false)) {
        auto* model = state->model;
        int sequence = aim;
        if (state->weaponModel && layer->dispatchTo != -1) {
            model = state->weaponModel;
            sequence = layer->dispatchTo;
        }
        if (sequence > 0) {
            const float walkBlend = GetPoseMappingParameter(Pose(14));
            const float runBlend = GetPoseMappingParameter(Pose(15));
            const float crouchBlend = GetPoseMappingParameter(Pose(16));
            auto tag = [&](int id, float fallback) {
                return sdk::GetAnySequenceAnimTag(model, sequence, id, fallback);
            };
            auto yawLimit = [&](int first, float fallback) {
                const float idleLimit = tag(first, fallback);
                const float walkLimit = tag(first + 2, idleLimit);
                const float runLimit = tag(first + 4, walkLimit);
                const float crouched = tag(first + 6, fallback);
                const float crouchMoving = tag(first + 8, crouched);
                return sdk::Lerp(duckAmount,
                    sdk::Lerp(runBlend, sdk::Lerp(walkBlend, idleLimit, walkLimit), runLimit),
                    sdk::Lerp(crouchBlend, crouched, crouchMoving));
            };
            auto pitchLimit = [&](int first, float fallback) {
                const float standing = tag(first, fallback);
                const float moving = tag(first + 2, standing);
                const float crouched = tag(first + 4, fallback);
                const float crouchMoving = tag(first + 6, crouched);
                return sdk::Lerp(duckAmount, sdk::Lerp(walkBlend, standing, moving),
                                 sdk::Lerp(crouchBlend, crouched, crouchMoving));
            };
            minYaw = yawLimit(9, -58);
            maxYaw = yawLimit(10, 58);
            minPitch = pitchLimit(19, -90);
            maxPitch = pitchLimit(20, 90);
        }
    }
    UpdateAnimLayer(sdk::AimMatrix, aim, 0, 1, 0);
}
} // namespace aw::csgo::mod
