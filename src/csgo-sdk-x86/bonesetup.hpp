#pragma once
#include "mathlib.hpp"
#include <cstddef>
#include <cstdint>

namespace aw {
class alignas(16) QuaternionAligned : public Quaternion {};
}

namespace aw::csgo::sdk {
class UtlSymbol;
// Offsets are relative to the start of the corresponding studio file record.
namespace detail {
template<class T>
T* studioOffset(void* record, int offset) {
    return reinterpret_cast<T*>(static_cast<std::byte*>(record) + offset);
}
template<class T>
const T* studioOffset(const void* record, int offset) {
    return reinterpret_cast<const T*>(static_cast<const std::byte*>(record) + offset);
}
}
struct StudioBone {
    int nameOffset;
    int parent;
    std::byte fields8[152];
    int flags;
    std::byte fields164[52];
    const char* Name() const { return detail::studioOffset<char>(this, nameOffset); }
};
struct StudioPoseParamDesc {
    int nameOffset, flags;
    float start, end, loop;
    const char* Name() const { return detail::studioOffset<char>(this, nameOffset); }
};
struct StudioHitbox {
    int bone, group;
    Vector3 mins, maxs;
    int nameOffset;
    EulerAngles rotation;
    float radius;
    int unused[4];
};
struct StudioHitboxSet {
    int nameOffset, count, hitboxOffset;
};
struct StudioAnimTag {
    int index;
    float cycle;
    int nameOffset;
    const char* Name() const { return detail::studioOffset<char>(this, nameOffset); }
};
struct StudioActivityModifier {
    int nameOffset;
    const char* Name() const { return detail::studioOffset<char>(this, nameOffset); }
};
struct StudioSequenceDesc {
    int baseOffset, labelOffset, activityNameOffset, flags, activity;
    std::byte fields20[84];
    float fadeIn, fadeOut;
    std::byte fields112[72];
    int modifierOffset, modifierCount;
    int tagOffset, tagCount;
    std::byte fields200[12];
    StudioAnimTag* Tags() { return detail::studioOffset<StudioAnimTag>(this, tagOffset); }
    const StudioActivityModifier* ActivityModifier(int index) const {
        if (index <= 0 || index >= modifierCount) return nullptr;
        return detail::studioOffset<StudioActivityModifier>(this, modifierOffset) + index;
    }
};
struct matrix3x4_t {
    float m[3][4];
    operator Matrix3x4();
};
struct StudioAttachment {
    int nameOffset, flags, localBone;
    matrix3x4_t local;
    int unused[8];
};
extern unsigned int ATTACHMENT_FLAG_WORLD_ALIGN;
class AttachmentData {
public:
    Matrix3x4 world;
    EulerAngles angles;
    Vector3 velocity;
    unsigned int frame, flags;
};
static_assert(sizeof(AttachmentData) == 80);
struct StudioIKLink {
    int bone;
    Vector3 kneeDirection;
    Vector3 unused;
};
struct StudioIKChain {
    int nameOffset, type, linkCount, linkOffset;
    const StudioIKLink* Links() const {
        return reinterpret_cast<const StudioIKLink*>(reinterpret_cast<const char*>(this) + linkOffset);
    }
};
// Prefixes of the optional secondary header and its linear-bone table.
struct StudioLinearBone {
    std::byte fields0[4];
    int flagsOffset;
    int* Flags() { return detail::studioOffset<int>(this, flagsOffset); }
};
struct StudioHdr2 {
    std::byte fields0[16];
    int linearBoneOffset;
    StudioLinearBone* LinearBones() {
        return linearBoneOffset ? detail::studioOffset<StudioLinearBone>(this, linearBoneOffset) : nullptr;
    }
};
struct StudioHdr {
    std::byte fields0[104];
    Vector3 hullMin, hullMax;
    std::byte fields128[28];
    int boneCount, boneOffset;
    std::byte fields164[8];
    int hitboxSetCount, hitboxSetOffset;
    std::byte fields180[8];
    int localSequenceCount, localSequenceOffset;
    std::byte fields196[44];
    int attachmentCount;
    int attachmentOffset;
    std::byte fields248[36];
    int ikChainCount, ikChainOffset;
    std::byte fields292[8];
    int poseParameterCount, poseParameterOffset;
    std::byte fields308[28];
    int includeModelCount;
    std::byte fields340[24];
    int boneTableByNameOffset;
    std::byte fields368[32];
    int secondaryHeaderOffset;
    StudioBone* Bones() {
        return detail::studioOffset<StudioBone>(this, boneOffset);
    }
    const StudioBone* Bones() const {
        return detail::studioOffset<StudioBone>(this, boneOffset);
    }
    const uint8_t* BoneTableByName() const {
        return detail::studioOffset<uint8_t>(this, boneTableByNameOffset);
    }
    StudioSequenceDesc& LocalSequence(int index) {
        // The local lookup in the binary accepts index == localSequenceCount.
        if (index < 0 || index > localSequenceCount) index = 0;
        return detail::studioOffset<StudioSequenceDesc>(this, localSequenceOffset)[index];
    }
    StudioAttachment& LocalAttachment(int index) {
        return detail::studioOffset<StudioAttachment>(this, attachmentOffset)[index];
    }
    StudioPoseParamDesc& LocalPoseParameter(int index) {
        return detail::studioOffset<StudioPoseParamDesc>(this, poseParameterOffset)[index];
    }
    StudioLinearBone* LinearBones() {
        if (!secondaryHeaderOffset) return nullptr;
        return detail::studioOffset<StudioHdr2>(this, secondaryHeaderOffset)->LinearBones();
    }
};
struct VirtualModel {
    struct Generic { int group, index; };
    struct Sequence { int flags, activity, group, index; };
    std::byte fields0[8];
    Sequence* sequences;
    std::byte fields12[8];
    int sequenceCount;
    std::byte fields24[24];
    Generic* attachments;
    std::byte fields52[8];
    int attachmentCount;
    std::byte fields64[4];
    Generic* poseParameters;
    int allocated, growSize, poseParameterCount;
    std::byte fields84[4];
    struct Group { std::byte fields0[24]; int* masterBone; std::byte fields28[116]; };
    Group* groups;
};
class ModelHdr {
public:
    StudioAttachment& GetAttachment(int index);
    StudioPoseParamDesc& GetPoseParameter(int index);
    StudioSequenceDesc& GetSequenceDesc(int index);
    int PoseParameterCount() const;
    int SequenceCount() const { return virtualModel ? virtualModel->sequenceCount : studio->localSequenceCount; }
    int SequenceActivity(int sequence);
    int SelectWeightedSequence(int activity, const UtlSymbol* modifiers, int count);
    static unsigned int __init_m_SetActivityForSequence(), m_SetActivityForSequence;
    static unsigned int __init_m_ActivityToSequenceMapping_ReleaseMapping(), m_ActivityToSequenceMapping_ReleaseMapping;
    static unsigned int __init_m_ActivityToSequenceMapping_FindMapping(), m_ActivityToSequenceMapping_FindMapping;
    static unsigned int __init_m_ActivityToSequenceMapping_SelectWeightedSequenceFromModifiers();
    static unsigned int m_ActivityToSequenceMapping_SelectWeightedSequenceFromModifiers;
    StudioHdr* studio;
    VirtualModel* virtualModel;
    static void Destruct(ModelHdr* model);
    static unsigned int __init_m_Constructor(), __init_m_Destructor(), __init_m_Init();
    static unsigned int __init_m_GroupStudioHdr();
    static unsigned int m_Constructor, m_Destructor, m_Init, m_GroupStudioHdr;
    // The engine allocates 140 bytes for a model wrapper.
    std::byte fields8[40];
    int* boneFlags;
    std::byte fields52[16];
    int* boneParents;
    std::byte fields72[16];
    void* activityMapping;
    std::byte fields92[48];
};
class PoseDebugger;
class IKContext;
unsigned int __init_g_Studio_SolveIK();
extern unsigned int g_Studio_SolveIK;
bool Studio_SolveIK(int thigh, int knee, int ankle, Vector3& target, Matrix3x4* bones);
class BoneSetup {
public:
    BoneSetup(const ModelHdr* model, int boneMask, const float* parameters, PoseDebugger* debugger);
    void InitPose(Vector3* positions, QuaternionAligned* rotations);
    void AccumulatePose(Vector3* positions, Quaternion* rotations, int sequence, float cycle, float weight, float time, IKContext* ik);
    void CalcAutoplaySequences(Vector3* positions, Quaternion* rotations, float time, IKContext* ik);
    void CalcBoneAdj(Vector3* positions, Quaternion* rotations, const float* controllers);
    static unsigned int __init_s_InitPose(), s_InitPose;
    static unsigned int __init_s_AccumulatePose(), s_AccumulatePose;
    static unsigned int __init_s_CalcAutoplaySequences(), s_CalcAutoplaySequences;
    static unsigned int __init_s_CalcBoneAdj(), s_CalcBoneAdj;
private:
    const ModelHdr* model;
    int boneMask;
    const float* parameters;
    PoseDebugger* debugger;
};

int Studio_BoneIndexByName(StudioHdr* studio, const char* name);
void Studio_BuildMatrices(StudioHdr* studio, const EulerAngles& angles, const Vector3& origin,
                          const Vector3* positions, const QuaternionAligned* rotations, float scale,
                          Matrix3x4* boneToWorld, int boneMask);
float Studio_GetPoseParameter(ModelHdr* model, int index, float normalized);
float Studio_SetPoseParameter(ModelHdr* model, int index, float value, float& normalized);

static_assert(sizeof(StudioBone) == 216 && sizeof(StudioPoseParamDesc) == 20);
static_assert(sizeof(StudioSequenceDesc) == 212 && sizeof(StudioAnimTag) == 12);
static_assert(sizeof(StudioActivityModifier) == 4 && sizeof(StudioAttachment) == 92);
static_assert(offsetof(StudioSequenceDesc, modifierOffset) == 184 && offsetof(StudioSequenceDesc, tagOffset) == 192);
static_assert(offsetof(StudioHdr, secondaryHeaderOffset) == 400);
static_assert(offsetof(StudioHdr, boneTableByNameOffset) == 364);
} // namespace aw::csgo::sdk
