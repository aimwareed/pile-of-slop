#include "bonesetup.hpp"
#include <cmath>
#include <cstring>
#include <limits>

namespace aw::csgo::sdk {

BoneSetup::BoneSetup(const ModelHdr* model, int boneMask, const float* parameters, PoseDebugger* debugger)
    : model(model), boneMask(boneMask), parameters(parameters), debugger(debugger) {}


int ModelHdr::PoseParameterCount() const {
    if (virtualModel) return virtualModel->poseParameterCount;
    return studio ? studio->poseParameterCount : 0;
}

StudioPoseParamDesc& ModelHdr::GetPoseParameter(int index) {
    StudioHdr* groupStudio = studio;
    if (virtualModel) {
        const int group = virtualModel->poseParameters[index].group;
        if (group) {
            using GroupStudioHdr = StudioHdr* (__thiscall*)(ModelHdr*, int);
            groupStudio = reinterpret_cast<GroupStudioHdr>(m_GroupStudioHdr)(this, group);
        }
        index = virtualModel->poseParameters[index].index;
    }
    return groupStudio->LocalPoseParameter(index);
}

int Studio_BoneIndexByName(StudioHdr* studio, const char* name) {
    const auto* bones = studio->Bones();
    const auto* sorted = studio->BoneTableByName();
    int first = 0, last = studio->boneCount - 1;
    while (first <= last) {
        const int middle = first + (last - first) / 2;
        const int index = sorted[middle];
        const int comparison = _stricmp(bones[index].Name(), name);
        if (comparison == 0) return index;
        if (comparison < 0) first = middle + 1;
        else last = middle - 1;
    }
    return -1;
}

void Studio_BuildMatrices(StudioHdr* studio, const EulerAngles& angles, const Vector3& origin,
                          const Vector3* positions, const QuaternionAligned* rotations, float scale,
                          Matrix3x4* boneToWorld, int boneMask) {
    Matrix3x4 root(angles, origin);
    constexpr float epsilon = std::numeric_limits<float>::epsilon();
    if (scale < 1.0f - epsilon || scale > 1.0f + epsilon) {
        const Vector3 pos = root.Position();
        root.SetPosition({(pos.x - origin.x) * scale + origin.x, (pos.y - origin.y) * scale + origin.y,
                          (pos.z - origin.z) * scale + origin.z});
        for (auto& row : root.m)
            for (int i = 0; i < 3; ++i) row[i] *= scale;
    }
    const auto* bones = studio->Bones();
    for (int i = 0; i < studio->boneCount; ++i) {
        if (!(bones[i].flags & boneMask)) continue;
        const Matrix3x4 local(rotations[i], positions[i]);
        const auto& parent = bones[i].parent == -1 ? root : boneToWorld[bones[i].parent];
        boneToWorld[i] = parent.Multiply(local);
    }
}

float Studio_GetPoseParameter(ModelHdr* model, int index, float normalized) {
    if (index < 0 || index >= model->PoseParameterCount()) return 0.0f;
    const auto& pose = model->GetPoseParameter(index);
    return (pose.end - pose.start) * normalized + pose.start;
}
float Studio_SetPoseParameter(ModelHdr* model, int index, float value, float& normalized) {
    if (index < 0 || index >= model->PoseParameterCount()) {
        normalized = 0.0f;
        return 0.0f;
    }
    const auto& pose = model->GetPoseParameter(index);
    if (pose.loop != 0.0f) {
        const float wrap = (pose.start + pose.end + pose.loop) * 0.5f;
        value -= std::floor((pose.loop - wrap + value) / pose.loop) * pose.loop;
    }
    normalized = (value - pose.start) / (pose.end - pose.start);
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    return (pose.end - pose.start) * normalized + pose.start;
}
} // namespace aw::csgo::sdk
