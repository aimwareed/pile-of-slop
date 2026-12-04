#include "replicated_animation.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod {
std::vector<std::string> g_szWeaponPrefixLookupTable{
    "knife", "pistol", "smg", "rifle", "shotgun", "sniper", "heavy", "c4", "grenade", "knife"
};

const char* ReplicatedAnimState::GetWeaponPrefix() {
    int type = state->weaponType;
    if (state->itemDefinition == 27) type = 3;
    else if (state->itemDefinition == 31) type = 1;
    else if (type == 11) type = 9;
    return g_szWeaponPrefixLookupTable[std::clamp(type, 0, static_cast<int>(g_szWeaponPrefixLookupTable.size()) - 1)].c_str();
}

void ReplicatedAnimState::AddActivityModifier(const char* name) {
    if (name) {
        auto* table = reinterpret_cast<sdk::UtlSymbolTable*>(sdk::g_ActivityModifiersTable);
        activityModifiers.push_back(table->AddString(name));
    }
}
void ReplicatedAnimState::UpdateActivityModifiers() {
    activityModifiers.clear();
    AddActivityModifier(GetWeaponPrefix());
    if (speedAsWalk > 0.25f) AddActivityModifier("moving");
    if (duckAmount > 0.55f) AddActivityModifier("crouch");
}
sdk::Activity ReplicatedAnimState::GetLayerActivity(sdk::animstate_layer_t index) {
    auto* layer = layers.GetOverlay(index, false);
    return sdk::Activity(layer ? state->model->SequenceActivity(layer->sequence) : -1);
}
int ReplicatedAnimState::SelectSequenceFromActMods(sdk::Activity activity) {
    return state->model->SelectWeightedSequence(static_cast<int>(activity), activityModifiers.data(),
                                                static_cast<int>(activityModifiers.size()));
}
float ReplicatedAnimState::SimulatedRandomFloat(float low, float high) {
    return player == sdk::GetLocalPlayer() ? sdk::RandomFloat(low, high) : (high - low) * 0.5f + low;
}

void ReplicatedAnimState::ModifyEyePosition(Vector3& eye, Matrix3x4* bones) {
    if (!state || !state->IsValid() || state->head == -1) return;
    if (!landing && duckAmount == 0 && state->ground.IsValid()) return;
    const float headHeight = bones[state->head].Position().z + 1.7f;
    if (eye.z > headHeight) {
        const float blend = sdk::SimpleSplineRemapValClamped(eye.z - headHeight, 4, 10, 0, 1);
        eye.z = sdk::Lerp(blend, eye.z, headHeight);
    }
}

void ReplicatedAnimState::SetUpAliveloop() {
    constexpr auto index = sdk::AliveLoop;
    constexpr auto activity = sdk::Activity(981);
    auto* layer = layers.GetOverlay(index, false);
    auto randomizeRate = [&] {
        if (!layer) return;
        const float cycleRate = sdk::GetSequenceCycleRate(state->model, layer->sequence, pose.data());
        layer->playbackRate = SimulatedRandomFloat(0.8f, 1.1f) * cycleRate;
    };
    if (GetLayerActivity(index) != activity) {
        SetLayerSequence(index, SelectSequenceFromActMods(activity));
        const float cycle = SimulatedRandomFloat(0, 1);
        if (layer) layer->cycle = cycle;
        randomizeRate();
    } else if (weapon && weapon != previousWeapon) {
        const float cycle = GetLayerCycle(index);
        SetLayerSequence(index, SelectSequenceFromActMods(activity));
        if (layer) layer->cycle = cycle;
    } else if (IsLayerSequenceCompleted(index)) {
        randomizeRate();
    } else {
        SetLayerWeight(index, sdk::RemapValClamped(speedAsRun, 0.55f, 0.9f, 1, 0));
    }
    if (layer && std::fabs(layer->playbackRate) > 0)
        layer->cycle = sdk::ClampCycle(layer->cycle + layer->playbackRate * deltaTime);
}

void ReplicatedAnimState::SetUpFlashedReaction() {
    if (state->simulationTime > flashEndTime) {
        SetLayerWeight(sdk::Flashed, 0);
        flashed = false;
        return;
    }
    if (!flashed) {
        SetLayerSequence(sdk::Flashed, SelectSequenceFromActMods(sdk::Activity(960)));
        flashed = true;
    }
    const float fade = sdk::RemapValClamped(state->simulationTime, flashStartTime, flashEndTime, 1, 0);
    if (auto* layer = layers.GetOverlay(sdk::Flashed, false)) {
        layer->playbackRate = layer->cycle = 0;
        const float previous = layer->weight;
        const float weight = sdk::SimpleSpline(fade);
        SetLayerWeight(sdk::Flashed, weight);
        SetLayerWeightRate(sdk::Flashed, weight >= previous ? 0 : previous);
    }
}

void ReplicatedAnimState::SetUpFlinch() {
    int activity = -1;
    if (player && player->Property<float>(sdk::BaseCombatCharacter::__prop_GetTimeOfLastInjury) > lastInjuryTime) {
        lastInjuryTime = player->Property<float>(sdk::BaseCombatCharacter::__prop_GetTimeOfLastInjury);
        const bool finished = IsLayerSequenceCompleted(sdk::Flinch) || GetLayerWeight(sdk::Flinch) <= 0;
        const int group = player->Property<int>(sdk::BaseCombatCharacter::__prop_LastHitGroup);
        if (player->Property<float>(sdk::CSPlayer::__prop_GetMolotovDamageTime) == lastInjuryTime) {
            if (finished) activity = 984;
        } else if (finished || GetLayerActivity(sdk::Flinch) != sdk::Activity(983) || group == 1) {
            const int direction = player->Property<int>(sdk::BaseCombatCharacter::__prop_GetLastInjuryRelativeDirection);
            constexpr const char* directions[]{"front", "front", "back", "left", "right"};
            if (direction >= 0 && direction < 5) AddActivityModifier(directions[direction]);
            switch (group) {
            case 0: case 3: AddActivityModifier("gut"); break;
            case 1: AddActivityModifier("head"); break;
            case 2: AddActivityModifier("chest"); break;
            case 4: case 5: case 6: case 7: {
                const bool left = group == 4 || group == 6;
                if (direction != (left ? 3 : 4)) AddActivityModifier(left ? "left" : "right");
                AddActivityModifier(group <= 5 ? "arm" : "leg");
                break;
            }
            }
            activity = group == 1 ? 983 : 982;
        }
    }
    if (activity != -1) {
        SetLayerSequence(sdk::Flinch, SelectSequenceFromActMods(sdk::Activity(activity)));
        UpdateActivityModifiers();
    }
    if (auto* layer = layers.GetOverlay(sdk::Flinch, false)) {
        SetLayerWeight(sdk::Flinch, layer->sequence > 0 ? GetLayerIdealWeightFromSeqCycle(sdk::Flinch) : 0);
        if (std::fabs(layer->playbackRate) > 0) {
            const float next = layer->cycle + layer->playbackRate * deltaTime;
            layer->cycle = sdk::ClampCycle(next >= 1 ? 0.999f : next);
        }
    }
}

void ReplicatedAnimState::SetUpLean() {
    const float elapsed = state->simulationTime - lastLeanSampleTime;
    if (elapsed > 0.025f) {
        lastLeanSampleTime = state->simulationTime;
        const float inverse = 1.0f / std::min(elapsed, 0.1f);
        acceleration = {(state->velocity.x - lastLeanVelocity.x) * inverse,
                        (state->velocity.y - lastLeanVelocity.y) * inverse, 0};
        lastLeanVelocity = state->velocity;
    }
    smoothedAcceleration = sdk::Approach(acceleration, smoothedAcceleration, deltaTime * 800);
    const float yaw = smoothedAcceleration.Angles({0, 0, 1}).yaw;
    leanWeight = (1 - ladderWeight) * std::clamp(smoothedAcceleration.Length() * (1.0f / 260) * speedAsRun, 0.0f, 1.0f);
    SetPoseMappingParameter(sdk::animstate_pose_param_idx_t(0), AngleNormalize(footYaw - yaw));
    auto* layer = layers.GetOverlay(sdk::Lean, false);
    if (!layer || layer->sequence <= 0) SetLayerSequence(sdk::Lean, sdk::LookupSequence(state->model, "lean"));
    SetLayerWeight(sdk::Lean, leanWeight);
}
} // namespace aw::csgo::mod
