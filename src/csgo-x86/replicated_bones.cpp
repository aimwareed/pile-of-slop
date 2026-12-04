#include "replicated_animation.hpp"
#include "../csgo-sdk-x86/ikcontext.hpp"
#include "../csgo-sdk-x86/studiorender.hpp"
#include <algorithm>
#include <cstring>

namespace aw::csgo::mod {
ReplicatedBoneState::ReplicatedBoneState() : ik(std::make_unique<sdk::IKContext>()) {
    merge.poseMap[0] = -1;
    merge.boneMap[0] = -1;
}
ReplicatedBoneState::~ReplicatedBoneState() = default;

ReplicatedPlayerLock::ReplicatedPlayerLock(ReplicatedBoneState* bones, sdk::ModelHdr* model,
        sdk::ModelHdr* weapon, float interval, float time) : state(bones), cache(sdk::MDLCache::Get()) {
    cache->vtable->beginLock(cache);
    state->locked = true;
    state->UpdateFromCustom(model, weapon, interval, time);
}
ReplicatedPlayerLock::ReplicatedPlayerLock(ReplicatedBoneState* bones, sdk::CSPlayer* player, float interval, float time)
    : state(bones), cache(sdk::MDLCache::Get()) {
    cache->vtable->beginLock(cache);
    state->locked = true;
    state->UpdateFromCSPlayer(player, interval, time);
}
ReplicatedPlayerLock::~ReplicatedPlayerLock() {
    state->locked = false;
    cache->vtable->endLock(cache);
}

bool ReplicatedBoneState::IsValid() {
    return model && model->studio;
}

void ReplicatedBoneState::UpdateFromCustom(sdk::ModelHdr* player, sdk::ModelHdr* weapon, float, float time) {
    serverTime = simulationTime = time;
    model = player;
    modelIndex = 1;
    moveType = 2;
    flags = 1;
    viewOffset = {0, 0, 64};
    ground = sdk::BaseHandle(1);
    mins = {-16, -16, 0};
    maxs = {16, 16, 72};
    animSetVersion = 2;
    if (weapon) {
        weaponModel = weapon;
        merge.Init(weapon, player);
    }
    head = sdk::Studio_BoneIndexByName(player->studio, "head_0");
    spine = sdk::Studio_BoneIndexByName(player->studio, "spine_3");
    ankleLeft = sdk::Studio_BoneIndexByName(player->studio, "ankle_L");
    ankleRight = sdk::Studio_BoneIndexByName(player->studio, "ankle_R");
    itemDefinition = 11;
    weaponType = 5;
}

namespace {
void markMergedBone(sdk::ModelHdr* model, int index) {
    constexpr int usedByBoneMerge = 0x40000;
    if (model->boneFlags[index] & usedByBoneMerge) return;
    for (int bone = index; bone != -1; bone = model->boneParents[bone]) {
        auto* studio = model->studio;
        studio->Bones()[bone].flags |= usedByBoneMerge;
        if (auto* linear = studio->LinearBones()) linear->Flags()[bone] |= usedByBoneMerge;
        model->boneFlags[bone] |= usedByBoneMerge;
    }
}
}
void BoneMergeCache::Init(sdk::ModelHdr* source, sdk::ModelHdr* target) {
    if (!source->studio || !target->studio) return;
    if (source == sourceModel && source->studio == sourceStudio && target == targetModel && target->studio == targetStudio)
        return;
    sourceModel = source;
    sourceStudio = source->studio;
    targetModel = target;
    targetStudio = target->studio;
    pairCount = 0;
    for (int i = 0; i < sourceStudio->boneCount; ++i) {
        auto& bone = sourceStudio->Bones()[i];
        int targetBone = sdk::Studio_BoneIndexByName(targetStudio, bone.Name());
        if (targetBone < 0) continue;
        boneMap[i] = static_cast<short>(targetBone);
        pairs[pairCount++] = {static_cast<short>(i), static_cast<short>(targetBone)};
        markMergedBone(target, targetBone);
        markMergedBone(source, i);
    }
    for (int i = 0; i < 24; ++i) {
        poseMap[i] = -1;
        if (i >= target->PoseParameterCount()) continue;
        const char* name = target->GetPoseParameter(i).Name();
        for (int j = 0; j < 24 && j < source->PoseParameterCount(); ++j) {
            if (std::strcmp(name, source->GetPoseParameter(j).Name()) == 0) {
                poseMap[i] = j;
                break;
            }
        }
    }
}
}

namespace aw::csgo::mod {
void ReplicatedBoneState::SetupBones(const Vector3& origin, const EulerAngles& modelAngles, const EulerAngles& eyeAngles,
        std::array<float, 24>& pose, ReplicatedAnimLayers& layers, Matrix3x4* output, int mask) {
    if (!IsValid()) {
        std::fill_n(output, 256, Matrix3x4(modelAngles, origin));
        return;
    }
    auto* studio = model->studio;
    alignas(16) Vector3 positions[256];
    QuaternionAligned rotations[256];
    sdk::BoneBitList computed{};
    ik->Init(model, modelAngles, origin, serverTime, ++boneFrame, mask);
    GetSkeleton(model, positions, rotations, mask, origin, modelAngles, pose, layers);
    ik->UpdateTargets(positions, rotations, output, computed);
    CalculateIKLocks(origin, modelAngles);
    ik->SolveDependencies(positions, rotations, output, computed);
    sdk::Studio_BuildMatrices(studio, modelAngles, origin, positions, rotations, scale, output, mask);
    ClampBonesBoundingBox(output, mask, origin, eyeAngles);
}

float ReplicatedBoneState::GetLayerSequenceCycleRate(sdk::AnimationLayer* layer, int sequence, std::array<float, 24>& pose) {
    UpdateDispatchLayer(layer, weaponModel, sequence);
    if (layer->dispatchTo == -1) return sdk::GetSequenceCycleRate(model, sequence, pose.data());
    return sdk::GetSequenceCycleRate(layer->dispatchModel, layer->dispatchTo, pose.data());
}
}

namespace aw::csgo::mod {
bool ReplicatedBoneState::UpdateDispatchLayer(sdk::AnimationLayer* layer, sdk::ModelHdr* destination, int sequence) {
    if (!layer) return false;
    if (!destination) {
        layer->dispatchTo = -1;
        return false;
    }
    if (layer->dispatchModel != destination || layer->dispatchFrom != sequence ||
        layer->dispatchTo >= destination->SequenceCount()) {
        layer->dispatchModel = destination;
        layer->dispatchFrom = sequence;
        const char* label = "";
        if (sequence >= 0 && sequence < model->SequenceCount()) {
            const auto& descriptor = model->GetSequenceDesc(sequence);
            label = reinterpret_cast<const char*>(&descriptor) + descriptor.labelOffset;
        }
        if (team == 2) {
            const std::string teamLabel = std::string(label) + "_t";
            layer->dispatchTo = sdk::LookupSequence(destination, teamLabel.c_str());
            if (layer->dispatchTo > 0) return true;
        }
        layer->dispatchTo = sdk::LookupSequence(destination, label);
    }
    return layer->dispatchTo > 0;
}
}
