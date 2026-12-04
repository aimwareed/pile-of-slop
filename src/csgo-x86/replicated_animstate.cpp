#include "replicated_animation.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../csgo-sdk-x86/classhelper.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <algorithm>
#include <cstring>
#include <iterator>

namespace aw::csgo::sdk {
const int s_animLayerOrderDefault[13]{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
const int s_animLayerOrderWeaponPost[13]{0, 2, 3, 4, 5, 6, 7, 1, 8, 9, 10, 11, 12};
}

namespace aw::csgo::mod {
AnimLayerSendProps g_animLayerProps;

sdk::AnimationLayer* ReplicatedAnimLayers::GetOverlay(int index, bool byOrder) {
    if (!count) return nullptr;
    index = std::clamp(index, 0, count - 1);
    if (byOrder) {
        for (int i = 0; i < count; ++i) {
            if (layers[i].order == index) return &layers[i];
        }
    }
    return &layers[index];
}

ReplicatedAnimState::ReplicatedAnimState(ReplicatedBoneState* bones, sdk::CSPlayer* owner)
    : state(bones), player(owner), layers{} {
    for (auto& mapping : poseMapping) mapping = {false, -1, ""};
    if (!g_animLayerProps.props[0]) {
        auto* base = sdk::GetSendTable(0x6d937fd4);
        auto* overlay = sdk::GetSendProp(base, 0x31b01ad2)->dataTable;
        auto* table = sdk::GetSendTable(overlay, 0x91d07df1)->props[1].dataTable;
        constexpr unsigned hashes[]{0xe2ab8734, 0xe7162c43, 0x6370d409, 0x5449d2d5, 0x81491768, 0x4eab7c83, 0x3b65d6f6};
        for (int i = 0; i < 7; ++i) g_animLayerProps.props[i] = sdk::GetSendProp(table, hashes[i]);
    }
    if (state) Reset();
    if (player) {
        for (int i = 0; i < layers.count; ++i) layers.layers[i].owner = player;
    }
    pose.fill(0);
}
ReplicatedAnimState::~ReplicatedAnimState() = default;

void ReplicatedAnimState::Reset() {
    layers.count = 13;
    ApplyLayerOrderPreset(sdk::s_animLayerOrderDefault, true);
    firstUpdate = true;
    flashStartTime = flashEndTime = 0;
    standWalk = {0, 0, 0.4f, 0.2f, 0};
    standRun = {0, 0, 0.2f, 0.4f, 0};
    crouchWalk = {};
    weapon = previousWeapon = player ? player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get() : nullptr;
    lastUpdateTime = deltaTime = eyeYaw = eyePitch = footYaw = 0;
    previousFootYaw = moveYaw = idealMoveYaw = moveYawDelta = 0;
    primaryCycle = moveWeight = field1104 = 0;
    duckAmount = duckOffset = field1116 = 0;
    position = previousPosition = {};
    smoothVelocity = direction = lastDirection = {};
    planarSpeed = verticalSpeed = 0;
    speedAsRun = speedAsWalk = speedAsCrouch = movingTime = stillTime = 0;
    onGround = true;
    jumping = false;
    nextLowerBodyUpdate = lowerBodyYaw = 0;
    field1220 = landing = false;
    field1224 = timeInAir = leftGroundHeight = runBlend = 0;
    landMultiplier = 1;
    justLanded = justLeftGround = false;
    groundBlend = 0;
    onLadder = adjusting = flashed = strafeActive = deployRateLimited = false;
    ladderWeight = ladderSpeed = 0;
    walkTransition = defusing = planting = false;
    activityModifiers.clear();
    field1284 = lastInjuryTime = lastLeanSampleTime = leanWeight = fields1336[0] = fields1336[1] = 0;
    lastLeanVelocity = acceleration = smoothedAcceleration = {};
    strafeWeight = field1352 = strafeCycle = 0;
    strafeSequence = -1;
    strafeTime = field1372 = 0;
    flags1376[0] = flags1376[1] = false;
    field1624 = transitionPenalty = field1640 = 0;
    previousMoveState = 0;
    staticApproachSpeed = 80;
    minYaw = -58;
    maxYaw = 58;
    minPitch = -90;
    maxPitch = 90;
}

bool ReplicatedAnimState::CacheSequences() {
    if (cachedModelIndex != state->modelIndex) {
        animSetVersion = state->animSetVersion;
        constexpr const char* names[]{"lean_yaw", "speed", "ladder_speed", "ladder_yaw", "move_yaw", "run",
            "body_yaw", "body_pitch", "death_yaw", "stand", "jump_fall", "aim_blend_stand_idle",
            "aim_blend_crouch_idle", "strafe_yaw", "aim_blend_stand_walk", "aim_blend_stand_run",
            "aim_blend_crouch_walk", "move_blend_walk", "move_blend_run", "move_blend_crouch"};
        for (int i = 0; i < 20; ++i) {
            if ((i == 5 && animSetVersion >= 2) || (i >= 17 && animSetVersion <= 0)) continue;
            poseMapping[i].Init(state->model, names[i]);
        }
        cachedModelIndex = state->modelIndex;
    }
    return cachedModelIndex > 0;
}

void ReplicatedAnimState::ApplyLayerOrderPreset(const int* order, bool force) {
    if (!force && layerOrder == order) return;
    layerOrder = order;
    for (int i = 0; i < 13; ++i) {
        if (auto* layer = layers.GetOverlay(order[i], false)) {
            layer->order = i;
            layer->dispatchModel = nullptr;
            layer->dispatchFrom = layer->dispatchTo = -1;
        }
    }
}

void ReplicatedAnimState::UpdateLayerOrderPreset(sdk::animstate_layer_t layer, int sequence) {
    if (layer == 1) {
        float tag = sdk::GetAnySequenceAnimTag(state->model, sequence, 27, 0);
        ApplyLayerOrderPreset(tag == 0 ? sdk::s_animLayerOrderDefault : sdk::s_animLayerOrderWeaponPost, false);
    }
}

void ReplicatedAnimState::Update(float yaw, float pitch) {
    if (!state || !state->IsValid() || !CacheSequences()) return;
    deltaTime = std::max(0.0f, state->simulationTime - lastUpdateTime);
    eyeYaw = AngleNormalize(yaw);
    eyePitch = AngleNormalize(pitch + state->thirdPersonRecoil);
    position = state->origin;
    weapon = player ? player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get() : nullptr;
    if (weapon != previousWeapon || firstUpdate) {
        for (int i = 0; i < 13; ++i) {
            if (auto* layer = layers.GetOverlay(i, false)) {
                layer->dispatchModel = nullptr;
                layer->dispatchFrom = layer->dispatchTo = -1;
            }
        }
    }
    float targetDuck = std::clamp(state->duckAmount + duckOffset, 0.0f, 1.0f);
    duckAmount = std::clamp(sdk::Approach(targetDuck, duckAmount, deltaTime * 6), 0.0f, 1.0f);
    SetUpVelocity();
    SetUpAimMatrix();
    SetUpWeaponAction();
    SetUpMovement();
    SetUpAliveloop();
    SetUpWholeBodyAction();
    SetUpFlashedReaction();
    SetUpFlinch();
    SetUpLean();
    angles = {0, footYaw, 0};
    previousWeapon = weapon;
    previousPosition = position;
    firstUpdate = false;
    lastUpdateTime = state->simulationTime;
    lastUpdateFrame = sdk::GlobalVars::Client().framecount;
}

ReplicatedAnimState& ReplicatedAnimState::operator=(const ReplicatedAnimState&) = default;

void ReplicatedAnimState::CopyFrom(const ReplicatedAnimState& other) {
    auto* oldState = state;
    auto* oldPlayer = player;
    *this = other;
    if (!player) player = oldPlayer;
    if (!state) state = oldState;
}

void ReplicatedAnimState::OnEnterPVS(sdk::CSPlayer* entity) {
    lastUpdateTime = entity->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    lowerBodyYaw = entity->Property<float>(sdk::CSPlayer::__prop_GetLowerBodyYawTarget);
    footYaw = entity->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles).yaw;
}

float ReplicatedAnimState::GetPoseMappingParameter(sdk::animstate_pose_param_idx_t param) {
    const auto& mapping = poseMapping[param];
    return mapping.initialized ? sdk::Studio_GetPoseParameter(state->model, mapping.index, pose[mapping.index]) : 0;
}
void ReplicatedAnimState::SetPoseMappingParameter(sdk::animstate_pose_param_idx_t param, float input) {
    const auto& mapping = poseMapping[param];
    if (mapping.initialized) sdk::Studio_SetPoseParameter(state->model, mapping.index, input, pose[mapping.index]);
}

float ReplicatedAnimState::GetLayerCycle(sdk::animstate_layer_t index) {
    auto* layer = layers.GetOverlay(index, false);
    return layer ? layer->cycle : 0;
}
float ReplicatedAnimState::GetLayerWeight(sdk::animstate_layer_t index) {
    auto* layer = layers.GetOverlay(index, false);
    return layer ? layer->weight : 0;
}
bool ReplicatedAnimState::IsLayerSequenceCompleted(sdk::animstate_layer_t index) {
    auto* layer = layers.GetOverlay(index, false);
    return layer && layer->cycle + layer->playbackRate * deltaTime >= 1;
}
float ReplicatedAnimState::GetLayerIdealWeightFromSeqCycle(sdk::animstate_layer_t index) {
    auto* layer = layers.GetOverlay(index, false);
    if (!layer) return 0;
    const auto& sequence = state->model->GetSequenceDesc(layer->sequence);
    float cycle = layer->cycle >= 0.999f ? 1 : layer->cycle;
    float weight = 1;
    if (sequence.fadeIn > 0 && cycle < sequence.fadeIn) weight = sdk::smoothstep_bounds(0, sequence.fadeIn, cycle);
    else if (sequence.fadeOut < 1 && cycle > sequence.fadeOut) weight = sdk::smoothstep_bounds(1, sequence.fadeOut, cycle);
    return weight < 0.0015f ? 0 : std::clamp(weight, 0.0f, 1.0f);
}

bool ReplicatedAnimState::LayerSequenceHasActMod(sdk::animstate_layer_t index, const char* name) {
    auto* layer = layers.GetOverlay(index, false);
    if (!layer) return false;
    const auto& sequence = state->model->GetSequenceDesc(layer->sequence);
    for (int i = 0; i < sequence.modifierCount; ++i) {
        const auto* modifier = sequence.ActivityModifier(i);
        if (modifier && std::strcmp(modifier->Name(), name) == 0) return true;
    }
    return false;
}

void ReplicatedAnimState::SetLayerWeight(sdk::animstate_layer_t index, float weight) {
    if (auto* layer = layers.GetOverlay(index, false)) layer->weight = std::clamp(weight, 0.0f, 1.0f);
}
void ReplicatedAnimState::SetLayerWeightRate(sdk::animstate_layer_t index, float previous) {
    if (deltaTime == 0) return;
    if (auto* layer = layers.GetOverlay(index, false)) layer->weightRate = (layer->weight - previous) / deltaTime;
}
void ReplicatedAnimState::SetLayerSequence(sdk::animstate_layer_t index, int sequence) {
    if (sequence <= 1) return;
    if (auto* layer = layers.GetOverlay(index, false)) {
        layer->sequence = sequence;
        layer->playbackRate = state->GetLayerSequenceCycleRate(layer, sequence, pose);
        layer->cycle = layer->weight = 0;
        UpdateLayerOrderPreset(index, sequence);
    }
}
void ReplicatedAnimState::UpdateAnimLayer(sdk::animstate_layer_t index, int sequence, float rate, float weight, float cycle) {
    if (sequence <= 1) return;
    if (auto* layer = layers.GetOverlay(index, false)) {
        layer->sequence = sequence;
        layer->playbackRate = rate;
        layer->weight = std::clamp(weight, 0.0f, 1.0f);
        layer->cycle = std::clamp(cycle, 0.0f, 1.0f);
        UpdateLayerOrderPreset(index, sequence);
    }
}
}
