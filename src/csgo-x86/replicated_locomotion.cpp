#include "replicated_animation.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/format.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::sdk {
const float CS_PLAYER_SPEED_RUN = 260.0f;
}

namespace aw::csgo::mod {
namespace {
float unit(float value) { return std::clamp(value, 0.0f, 1.0f); }
}

void ReplicatedAnimState::SetUpVelocity() {
    const Vector3 horizontal{state->velocity.x, state->velocity.y, 0};
    verticalSpeed = state->velocity.z;
    flags1376[1] = horizontal.LengthSqr() > lastLeanVelocity.LengthSqr();
    smoothVelocity = sdk::Approach(horizontal, smoothVelocity, deltaTime * 2000);
    direction = smoothVelocity.Normalized();
    planarSpeed = std::min(smoothVelocity.Length(), sdk::CS_PLAYER_SPEED_RUN);
    if (planarSpeed > 0) lastDirection = direction;
    const float maxSpeed = weapon ? std::max(reinterpret_cast<sdk::WeaponCSBase*>(weapon)->GetMaxSpeed(), 0.001f) : sdk::CS_PLAYER_SPEED_RUN;
    speedAsRun = unit(planarSpeed / maxSpeed);
    speedAsWalk = (1.923077f / maxSpeed) * planarSpeed;
    speedAsCrouch = (2.9411764f / maxSpeed) * planarSpeed;
    if (speedAsWalk >= 1) staticApproachSpeed = planarSpeed;
    else if (speedAsWalk < 0.5f) staticApproachSpeed = sdk::Approach(80, staticApproachSpeed, deltaTime * 60);

    const bool startedMoving = planarSpeed > 0 && movingTime <= 0;
    if (planarSpeed > 0) {
        movingTime += deltaTime;
        stillTime = 0;
    } else {
        stillTime += deltaTime;
        movingTime = 0;
    }

    previousFootYaw = footYaw;
    footYaw = std::clamp(footYaw, -360.0f, 360.0f);
    const float eyeDelta = AngleDiff(eyeYaw, footYaw);
    float range = sdk::Lerp(unit(speedAsWalk), 1, sdk::Lerp(runBlend, 0.8f, 0.5f));
    if (duckAmount > 0) range = sdk::Lerp(duckAmount * unit(speedAsCrouch), range, 0.5f);
    if (eyeDelta > range * maxYaw) footYaw = eyeYaw - std::fabs(range * maxYaw);
    else if (eyeDelta < range * minYaw) footYaw = eyeYaw + std::fabs(range * minYaw);
    footYaw = AngleNormalize(footYaw);
    if (planarSpeed > 0.1f || std::fabs(verticalSpeed) > 100) {
        footYaw = sdk::ApproachAngle(eyeYaw, footYaw, (30 + 20 * runBlend) * deltaTime);
        nextLowerBodyUpdate = state->simulationTime + 0.22f;
        lowerBodyYaw = eyeYaw;
    } else {
        footYaw = sdk::ApproachAngle(lowerBodyYaw, footYaw, deltaTime * 100);
        if (state->simulationTime > nextLowerBodyUpdate && std::fabs(AngleDiff(footYaw, eyeYaw)) > 35) {
            nextLowerBodyUpdate = state->simulationTime + 1.1f;
            lowerBodyYaw = eyeYaw;
        }
    }
    if (planarSpeed <= 1 && onGround && !onLadder && !landing && deltaTime > 0 &&
        std::fabs(AngleDiff(previousFootYaw, footYaw)) / deltaTime > 120) {
        SetLayerSequence(sdk::Adjust, SelectSequenceFromActMods(sdk::Activity(979)));
        adjusting = true;
    }
    if (auto* adjust = layers.GetOverlay(sdk::Adjust, false); adjust && adjust->weight > 0) {
        if (std::fabs(adjust->playbackRate) > 0) {
            const float next = adjust->cycle + adjust->playbackRate * deltaTime;
            adjust->cycle = sdk::ClampCycle(next >= 1 ? 0.999f : next);
        }
        if (std::fabs(adjust->weightRate) > 0) adjust->weight = unit(adjust->weight + adjust->weightRate * deltaTime);
    }
    if (planarSpeed > 0) {
        float yaw = RadToDeg(std::atan2(-smoothVelocity.y, -smoothVelocity.x));
        if (yaw < 0) yaw += 360;
        idealMoveYaw = AngleNormalize(AngleDiff(yaw, footYaw));
    }
    moveYawDelta = AngleNormalize(AngleDiff(idealMoveYaw, moveYaw));
    if (startedMoving && moveWeight <= 0) {
        moveYaw = idealMoveYaw;
        auto* movement = layers.GetOverlay(sdk::Movement, false);
        int sequence = movement ? movement->sequence : 0;
        if (sequence != -1 && state->model->GetSequenceDesc(sequence).tagCount > 0) {
            for (int tag = 1; tag <= 8; ++tag) {
                if (std::fabs(AngleDiff(moveYaw, 180.0f - (tag - 1) * 45.0f)) <= 22.5f) {
                    primaryCycle = sdk::GetFirstSequenceAnimTag(state->model, sequence, tag, 0, 1);
                    break;
                }
            }
        }
    } else if (GetLayerWeight(sdk::StrafeChange) >= 1) {
        moveYaw = idealMoveYaw;
    } else {
        const float blend = sdk::Lerp(duckAmount, unit(speedAsWalk), unit(speedAsCrouch));
        moveYaw = AngleNormalize(moveYaw + (sdk::Bias(blend, 0.18f) + 0.1f) * moveYawDelta);
    }
    using Pose = sdk::animstate_pose_param_idx_t;
    SetPoseMappingParameter(Pose(4), moveYaw);
    float bodyYaw = AngleDiff(eyeYaw, footYaw);
    if (bodyYaw >= 0 && maxYaw != 0) bodyYaw *= 58 / maxYaw;
    else if (minYaw != 0) bodyYaw *= -58 / minYaw;
    SetPoseMappingParameter(Pose(6), bodyYaw);
    const float pitch = AngleDiff(eyePitch, 0.0f);
    SetPoseMappingParameter(Pose(7), pitch * (pitch > 0 ? 90 / maxPitch : -90 / minPitch));
    SetPoseMappingParameter(Pose(1), speedAsWalk);
    SetPoseMappingParameter(Pose(9), 1 - groundBlend * duckAmount);
}

void ReplicatedAnimState::SetUpMovement() {
    using Pose = sdk::animstate_pose_param_idx_t;
    if (runBlend > 0 && runBlend < 1) runBlend = unit(runBlend + (walkTransition ? -2 : 2) * deltaTime);
    if (planarSpeed > 135.2f && walkTransition) {
        walkTransition = false;
        runBlend = std::max(runBlend, 0.01f);
    } else if (planarSpeed < 135.2f && !walkTransition) {
        walkTransition = true;
        runBlend = std::min(runBlend, 0.99f);
    }
    if (animSetVersion >= 2) {
        SetPoseMappingParameter(Pose(17), (1 - runBlend) * (1 - duckAmount));
        SetPoseMappingParameter(Pose(18), runBlend * (1 - duckAmount));
        SetPoseMappingParameter(Pose(19), duckAmount);
    } else SetPoseMappingParameter(Pose(5), runBlend);

    char name[64];
    FormatStringBufferN(name, "move_{}", GetWeaponPrefix());
    int sequence = sdk::LookupSequence(state->model, name);
    if (sequence == -1) sequence = sdk::LookupSequence(state->model, "move");
    if (state->moveState != previousMoveState) transitionPenalty += 10;
    previousMoveState = state->moveState;
    transitionPenalty = std::clamp(sdk::Approach(0, transitionPenalty, deltaTime * 40), 0.0f, 100.0f);
    const float target = sdk::Lerp(duckAmount, unit(speedAsWalk), unit(speedAsCrouch)) *
                         sdk::RemapValClamped(transitionPenalty, 90, 100, 1, 0);
    if (target >= moveWeight) moveWeight = target;
    else moveWeight = sdk::Approach(target, moveWeight, sdk::RemapValClamped(transitionPenalty, 0, 100, 2, 20) * deltaTime);
    const auto facing = EulerAngles(0, AngleNormalize(footYaw + moveYaw + 180), 0).Forward();
    moveWeight *= sdk::Bias(std::fabs(lastDirection.Dot(facing)), 0.2f);
    const float weight = moveWeight * groundBlend * std::max(1 - GetLayerWeight(sdk::LandOrClimb), 0.55f);
    float step = 0;
    if (planarSpeed > 0) {
        const float rate = sdk::GetSequenceCycleRate(state->model, sequence, pose.data());
        const float distance = sdk::GetSequenceMoveDist(state->model, sequence, pose.data());
        const float sequenceSpeed = distance / (1.0f / rate);
        step = rate * (planarSpeed / std::max(sequenceSpeed, 0.001f)) * sdk::Lerp(runBlend, 1, 0.85f) * deltaTime;
    }
    primaryCycle = sdk::ClampCycle(primaryCycle + step);
    UpdateAnimLayer(sdk::Movement, sequence, step, unit(weight), primaryCycle);

    strafing = state->strafing;
    if (state->local) {
        Vector3 forward, right;
        sdk::AngleVectors({0, footYaw, 0}, &forward, &right, nullptr);
        const float side = sdk::DotProduct(lastDirection, right.Normalized());
        const float front = sdk::DotProduct(lastDirection, forward);
        const int buttons = state->buttons;
        const int lateral = buttons & (512 | 1024), longitudinal = buttons & (8 | 16);
        strafing = (speedAsWalk >= 0.73f && ((lateral == 1024 && side < -0.63f) || (lateral == 512 && side > 0.63f))) ||
                   (speedAsWalk >= 0.65f && ((longitudinal == 8 && front < -0.55f) || (longitudinal == 16 && front > 0.55f)));
    }
    if (strafing) {
        if (!strafeActive) strafeTime = 0;
        strafeActive = true;
        strafeWeight = sdk::Approach(1, strafeWeight, deltaTime * 20);
        strafeCycle = sdk::Approach(0, strafeCycle, deltaTime * 10);
        SetPoseMappingParameter(Pose(13), AngleNormalize(moveYaw));
    } else if (strafeWeight > 0) {
        strafeTime += deltaTime;
        if (strafeTime > 0.08f) strafeWeight = sdk::Approach(0, strafeWeight, deltaTime * 5);
        strafeSequence = sdk::LookupSequence(state->model, "strafe");
        strafeCycle = unit(strafeCycle + sdk::GetSequenceCycleRate(state->model, strafeSequence, pose.data()) * deltaTime);
    }
    if (strafeWeight <= 0) strafeActive = false;

    const bool wasGrounded = onGround;
    onGround = (state->flags & 1) != 0;
    justLanded = !firstUpdate && !wasGrounded && onGround;
    justLeftGround = wasGrounded && !onGround;
    if (justLeftGround) leftGroundHeight = position.z;
    if (justLanded) {
        const float fall = sdk::RemapValClamped(std::fabs(leftGroundHeight - position.z), 12, 72, 0, 1);
        landMultiplier = std::clamp(sdk::Bias(timeInAir, 0.3f), 0.1f, 1.0f);
        duckOffset = std::max(landMultiplier, sdk::Bias(fall, 0.4f));
    } else duckOffset = sdk::Approach(0, duckOffset, 2 * deltaTime);
    groundBlend = unit(sdk::Approach(onGround ? 1 : 0, groundBlend, sdk::Lerp(duckAmount, 8, 16) * deltaTime));
    strafeWeight = unit(groundBlend * ((1 - duckAmount) * strafeWeight));
    if (strafeSequence != -1) UpdateAnimLayer(sdk::StrafeChange, strafeSequence, 0, strafeWeight, strafeCycle);

    const bool wasOnLadder = onLadder;
    onLadder = !onGround && state->moveType == 9;
    const bool leftLadder = wasOnLadder && !onLadder;
    if (ladderWeight > 0 || onLadder) {
        if (onLadder && !wasOnLadder) SetLayerSequence(sdk::LandOrClimb, SelectSequenceFromActMods(sdk::Activity(987)));
        ladderSpeed = unit(sdk::Approach(std::fabs(verticalSpeed) > 100 ? 1 : 0, ladderSpeed, 10 * deltaTime));
        ladderWeight = unit(sdk::Approach(onLadder ? 1 : 0, ladderWeight, (onLadder ? 5 : 10) * deltaTime));
        SetPoseMappingParameter(Pose(3), AngleDiff(state->ladderNormal.Angles().yaw, footYaw));
        const float cycle = GetLayerCycle(sdk::LandOrClimb) + (position.z - previousPosition.z) *
                            sdk::Lerp(ladderSpeed, 0.01f, 0.004f);
        SetPoseMappingParameter(Pose(2), ladderSpeed);
        if (GetLayerActivity(sdk::LandOrClimb) == sdk::Activity(987)) SetLayerWeight(sdk::LandOrClimb, ladderWeight);
        if (auto* layer = layers.GetOverlay(sdk::LandOrClimb, false)) layer->cycle = cycle;
        if (onLadder && GetLayerWeight(sdk::JumpOrFall) > 1 - ladderWeight) SetLayerWeight(sdk::JumpOrFall, 1 - ladderWeight);
    } else ladderSpeed = 0;

    auto advance = [&](sdk::animstate_layer_t index) {
        auto* layer = layers.GetOverlay(index, false);
        if (layer && std::fabs(layer->playbackRate) > 0) {
            const float cycle = layer->cycle + layer->playbackRate * deltaTime;
            layer->cycle = sdk::ClampCycle(cycle >= 1 ? 0.999f : cycle);
        }
    };
    if (onGround) {
        if (!landing && (justLanded || leftLadder)) {
            SetLayerSequence(sdk::LandOrClimb, SelectSequenceFromActMods(sdk::Activity(timeInAir > 1 ? 989 : 988)));
            if (auto* layer = layers.GetOverlay(sdk::LandOrClimb, false)) layer->cycle = 0;
            landing = true;
        }
        timeInAir = 0;
        if (landing && GetLayerActivity(sdk::LandOrClimb) != sdk::Activity(987)) {
            jumping = false;
            advance(sdk::LandOrClimb);
            advance(sdk::JumpOrFall);
            SetPoseMappingParameter(Pose(10), 0);
            if (IsLayerSequenceCompleted(sdk::LandOrClimb)) {
                landing = false;
                SetLayerWeight(sdk::LandOrClimb, 0);
                SetLayerWeight(sdk::JumpOrFall, 0);
                landMultiplier = 1;
            } else {
                SetLayerWeight(sdk::LandOrClimb, GetLayerIdealWeightFromSeqCycle(sdk::LandOrClimb) *
                               landMultiplier * std::clamp(1 - duckAmount, 0.2f, 1.0f));
                const float jump = GetLayerWeight(sdk::JumpOrFall);
                if (jump > 0) SetLayerWeight(sdk::JumpOrFall, sdk::Approach(0, jump, deltaTime * 10));
            }
        }
        if (!landing && !jumping && ladderWeight <= 0) SetLayerWeight(sdk::LandOrClimb, 0);
    } else if (!onLadder) {
        landing = false;
        if (justLeftGround || leftLadder) {
            if (!jumping) SetLayerSequence(sdk::JumpOrFall, SelectSequenceFromActMods(sdk::Activity(986)));
            timeInAir = 0;
        }
        timeInAir += deltaTime;
        advance(sdk::JumpOrFall);
        const float jump = GetLayerIdealWeightFromSeqCycle(sdk::JumpOrFall);
        if (jump > GetLayerWeight(sdk::JumpOrFall)) SetLayerWeight(sdk::JumpOrFall, jump);
        const float land = GetLayerWeight(sdk::LandOrClimb);
        if (land > 0) SetLayerWeight(sdk::LandOrClimb, land * sdk::smoothstep_bounds(0.2f, 0, timeInAir));
        SetPoseMappingParameter(Pose(10), unit(sdk::smoothstep_bounds(0.72f, 1.52f, timeInAir)));
    }
}
} // namespace aw::csgo::mod
