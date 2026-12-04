#include "replicated_animation.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-sdk-x86/ikcontext.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod {
void ReplicatedBoneState::GetSkeleton(sdk::ModelHdr* header, Vector3* positions, QuaternionAligned* rotations, int mask,
        const Vector3& origin, const EulerAngles& angles, std::array<float, 24>& pose, ReplicatedAnimLayers& layers) {
    sdk::BoneSetup base(header, mask, pose.data(), nullptr);
    base.InitPose(positions, rotations);
    base.AccumulatePose(positions, rotations, 0, 0, 1, serverTime, ik.get());
    if (weaponModel && weaponModel->studio) {
        constexpr int mergeMask = 0x40000;
        for (int i = 0; i < 24; ++i) {
            int index = merge.poseMap[i];
            if (index != -1) merge.poseValues[index] = pose[i];
        }
        sdk::IKContext weaponIK;
        weaponIK.Init(weaponModel, angles, origin, serverTime, 0, mergeMask);
        sdk::BoneSetup weaponSetup(weaponModel, mergeMask, merge.poseValues.data(), nullptr);
        alignas(16) Vector3 weaponPositions[256];
        QuaternionAligned weaponRotations[256];
        weaponSetup.InitPose(weaponPositions, weaponRotations);
        for (int order = 0; order < layers.count; ++order) {
            auto& layer = *layers.GetOverlay(order, true);
            if (layer.sequence <= 1 || layer.weight <= 0) continue;
            UpdateDispatchLayer(&layer, weaponModel, layer.sequence);
            if (layer.dispatchTo <= 0 || layer.dispatchTo >= weaponModel->SequenceCount()) {
                base.AccumulatePose(positions, rotations, layer.sequence, layer.cycle, layer.weight, serverTime, ik.get());
                continue;
            }
            for (int i = 0; i < merge.pairCount; ++i) {
                auto [source, target] = merge.pairs[i];
                if (merge.sourceModel->boneFlags[source] & mergeMask) {
                    weaponPositions[source] = positions[target];
                    weaponRotations[source] = rotations[target];
                }
            }
            ik->AddDependencies(header->GetSequenceDesc(layer.sequence), layer.sequence, layer.cycle, pose.data(), layer.weight);
            weaponSetup.AccumulatePose(weaponPositions, weaponRotations, layer.dispatchTo, layer.cycle, layer.weight, serverTime, &weaponIK);
            for (int i = 0; i < merge.pairCount; ++i) {
                auto [source, target] = merge.pairs[i];
                if (merge.sourceModel->boneFlags[source] & mergeMask) {
                    positions[target] = weaponPositions[source];
                    rotations[target] = weaponRotations[source];
                }
            }
            weaponIK.CopyTo(ik.get(), merge.boneMap.data());
        }
    } else {
        std::array<int, 15> order;
        order.fill(15);
        for (int i = 0; i < layers.count; ++i) {
            const auto& layer = layers.layers[i];
            if (layer.weight > 0 && layer.order >= 0 && layer.order < layers.count)
                order[layer.order] = i;
        }
        for (int i = 0; i < layers.count; ++i) {
            if (order[i] >= layers.count) continue;
            const auto& layer = layers.layers[order[i]];
            base.AccumulatePose(positions, rotations, layer.sequence, layer.cycle, layer.weight, serverTime, ik.get());
        }
    }
    if (ik) {
        sdk::IKContext autoplay;
        autoplay.Init(header, angles, origin, serverTime, 0, mask);
        base.CalcAutoplaySequences(positions, rotations, serverTime, &autoplay);
    } else {
        base.CalcAutoplaySequences(positions, rotations, serverTime, nullptr);
    }
    base.CalcBoneAdj(positions, rotations, boneControllers);
}

void ReplicatedBoneState::CalculateIKLocks(const Vector3& origin, const EulerAngles& angles) {
    sdk::TraceFilterSkipPlayers filter(nullptr, collisionGroup);
    constexpr unsigned mask = 0x200400b;
    for (int i = 0; i < ik->TargetCount(); ++i) {
        auto& target = ik->Targets()[i];
        if (!target.IsActive() || target.type != 3) continue;
        const float extent = std::max(target.radius, 1.0f);
        const Vector3 mins{-extent, -extent, 0}, maxs{extent, extent, 1};
        const float floor = origin.z + target.floor;
        Vector3 start{target.position.x, target.position.y, floor + target.height};
        Vector3 end{start.x, start.y, floor - target.height};
        auto trace = sdk::TraceHull(start, end, mins, maxs, mask, &filter);
        if (trace.startSolid) {
            trace = sdk::TraceHull(target.traceStart, target.position, mins, maxs, mask, &filter);
            start = trace.end;
            end = {start.x, start.y, start.z - target.height};
            trace = sdk::TraceHull(start, end, mins, maxs, mask, &filter);
            if (trace.startSolid) continue;
        }
        if (trace.DidHitWorld()) {
            target.SetPosWithNormalOffset(trace.end, trace.plane.normal);
            target.SetNormal(trace.plane.normal);
        } else {
            target.SetPos(trace.end);
            target.SetAngles(angles);
        }
    }
}

void ReplicatedBoneState::ClampBonesBoundingBox(Matrix3x4* bones, int mask, const Vector3& origin, const EulerAngles& eye) {
    const int count = model->studio->boneCount;
    if (head < 0 || head >= count || ankleLeft < 0 || ankleLeft >= count || ankleRight < 0 || ankleRight >= count) return;
    const Vector3 original = bones[head].Position();
    const Vector3 center{origin.x + viewOffset.x, origin.y + viewOffset.y, origin.z + viewOffset.z};
    Vector3 forward, right, up;
    eye.Vectors(&forward, &right, &up);
    const float sideways = right.Dot(original) - right.Dot(center);
    Vector3 adjusted = original;
    if (std::fabs(sideways) > 3) {
        const float correction = std::clamp(sideways, -3.0f, 3.0f) - sideways;
        adjusted.x += right.x * correction;
        adjusted.y += right.y * correction;
        adjusted.z += right.z * correction;
    }
    adjusted.z = std::min(adjusted.z, origin.z + maxs.z - 4);
    const float dx = adjusted.x - center.x, dy = adjusted.y - center.y;
    if (dx * dx + dy * dy > 121) {
        const float scale = 11 / std::sqrt(dx * dx + dy * dy);
        adjusted.x = center.x + scale * dx;
        adjusted.y = center.y + scale * dy;
    }
    const Vector3 offset{original.x - adjusted.x, original.y - adjusted.y, original.z - adjusted.z};
    if (std::fabs(offset.x) <= 0.001f && std::fabs(offset.y) <= 0.001f && std::fabs(offset.z) <= 0.001f) return;
    if (offset.LengthSqr() >= 900) return;

    Vector3 left = bones[ankleLeft].Position(), rightFoot = bones[ankleRight].Position();
    const float lowest = std::min(left.z, rightFoot.z);
    const auto* studio = model->studio;
    const auto* chains = reinterpret_cast<const sdk::StudioIKChain*>(reinterpret_cast<const char*>(studio) + studio->ikChainOffset);
    const sdk::StudioIKChain* leftChain = nullptr;
    const sdk::StudioIKChain* rightChain = nullptr;
    for (int i = 0; i < studio->ikChainCount && !(leftChain && rightChain); ++i) {
        for (int j = 0; j < chains[i].linkCount; ++j) {
            const int bone = chains[i].Links()[j].bone;
            if (bone == ankleLeft) leftChain = &chains[i];
            else if (bone == ankleRight) rightChain = &chains[i];
            if (leftChain && rightChain) break;
        }
    }
    bool solveLeft = false, solveRight = false;
    const bool grounded = ground.IsValid();
    for (int i = 0; i < studio->boneCount; ++i) {
        if (!(model->boneFlags[i] & mask)) continue;
        if (grounded && i == ankleLeft && leftChain) { solveLeft = true; continue; }
        if (grounded && i == ankleRight && rightChain) { solveRight = true; continue; }
        auto pos = bones[i].Position();
        float weight = 1;
        if (grounded && spine >= 0) {
            int parent = model->boneParents[i];
            while (parent >= 0 && parent != spine) parent = model->boneParents[parent];
            if (parent == -1) weight = sdk::RemapValClamped(pos.z - offset.z, lowest, original.z, 0, 1);
        }
        bones[i].SetPosition({pos.x - weight * offset.x, pos.y - weight * offset.y, pos.z - weight * offset.z});
    }
    if (solveLeft) sdk::Studio_SolveIK(leftChain->Links()[0].bone, leftChain->Links()[1].bone, ankleLeft, left, bones);
    if (solveRight) sdk::Studio_SolveIK(rightChain->Links()[0].bone, rightChain->Links()[1].bone, ankleRight, rightFoot, bones);
}
} // namespace aw::csgo::mod
