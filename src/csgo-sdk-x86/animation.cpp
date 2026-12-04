#include "animation.hpp"
#include <algorithm>
#include <cstring>

namespace aw::csgo::sdk {
const int MAX_POSE_PARAMETERS = 24;
animtaglookup_t::animtaglookup_t(const animtaglookup_t&) = default;
std::vector<animtaglookup_t> g_AnimTagLookupTable{
    {0, "ANIMTAG_UNINITIALIZED"},
    {1, "ANIMTAG_STARTCYCLE_N"},
    {2, "ANIMTAG_STARTCYCLE_NE"},
    {3, "ANIMTAG_STARTCYCLE_E"},
    {4, "ANIMTAG_STARTCYCLE_SE"},
    {5, "ANIMTAG_STARTCYCLE_S"},
    {6, "ANIMTAG_STARTCYCLE_SW"},
    {7, "ANIMTAG_STARTCYCLE_W"},
    {8, "ANIMTAG_STARTCYCLE_NW"},
    {9, "ANIMTAG_AIMLIMIT_YAWMIN_IDLE"},
    {10, "ANIMTAG_AIMLIMIT_YAWMAX_IDLE"},
    {11, "ANIMTAG_AIMLIMIT_YAWMIN_WALK"},
    {12, "ANIMTAG_AIMLIMIT_YAWMAX_WALK"},
    {13, "ANIMTAG_AIMLIMIT_YAWMIN_RUN"},
    {14, "ANIMTAG_AIMLIMIT_YAWMAX_RUN"},
    {15, "ANIMTAG_AIMLIMIT_YAWMIN_CROUCHIDLE"},
    {16, "ANIMTAG_AIMLIMIT_YAWMAX_CROUCHIDLE"},
    {17, "ANIMTAG_AIMLIMIT_YAWMIN_CROUCHWALK"},
    {18, "ANIMTAG_AIMLIMIT_YAWMAX_CROUCHWALK"},
    {19, "ANIMTAG_AIMLIMIT_PITCHMIN_IDLE"},
    {20, "ANIMTAG_AIMLIMIT_PITCHMAX_IDLE"},
    {21, "ANIMTAG_AIMLIMIT_PITCHMIN_WALKRUN"},
    {22, "ANIMTAG_AIMLIMIT_PITCHMAX_WALKRUN"},
    {23, "ANIMTAG_AIMLIMIT_PITCHMIN_CROUCH"},
    {24, "ANIMTAG_AIMLIMIT_PITCHMAX_CROUCH"},
    {25, "ANIMTAG_AIMLIMIT_PITCHMIN_CROUCHWALK"},
    {26, "ANIMTAG_AIMLIMIT_PITCHMAX_CROUCHWALK"},
    {28, "ANIMTAG_FLASHBANG_PASSABLE"},
    {27, "ANIMTAG_WEAPON_POSTLAYER"},
};

int IndexFromAnimTagName(const char* name) {
    for (std::size_t i = 1; i < g_AnimTagLookupTable.size(); ++i) {
        const auto& tag = g_AnimTagLookupTable[i];
        if (tag.name == name) return tag.index;
    }
    return -1;
}

StudioSequenceDesc& ModelHdr::GetSequenceDesc(int index) {
    auto* hdr = studio;
    if (virtualModel) {
        const int entry = index < 0 || index >= virtualModel->sequenceCount ? 0 : index;
        using GroupStudioHdr = StudioHdr* (__thiscall *)(ModelHdr*, int);
        hdr = reinterpret_cast<GroupStudioHdr>(m_GroupStudioHdr)(this, virtualModel->sequences[entry].group);
        index = virtualModel->sequences[entry].index;
    }
    return hdr->LocalSequence(index);
}

namespace {
int sequenceCount(const ModelHdr* model) {
    return model->virtualModel ? model->virtualModel->sequenceCount : model->studio->localSequenceCount;
}
template<class AcceptCycle>
float findTag(StudioSequenceDesc& desc, int index, float fallback, AcceptCycle accept) {
    auto* tags = desc.Tags();
    for (int i = 0; i < desc.tagCount; ++i) {
        auto& tag = tags[i];
        if (tag.index == -1) continue;
        if (tag.index == 0) tag.index = IndexFromAnimTagName(tag.Name());
        if (tag.index == index && accept(tag.cycle)) return tag.cycle;
    }
    return fallback;
}
}
float GetAnySequenceAnimTag(ModelHdr* model, int sequence, int tag, float fallback) {
    if (!model || !model->studio || sequence >= sequenceCount(model)) return fallback;
    return findTag(model->GetSequenceDesc(sequence), tag, fallback, [](float) { return true; });
}
float GetFirstSequenceAnimTag(ModelHdr* model, int sequence, int tag, float start, float end) {
    if (!model || sequence >= sequenceCount(model)) return start;
    return findTag(model->GetSequenceDesc(sequence), tag, start,
                   [start, end](float cycle) { return cycle >= start && cycle < end; });
}
int LookupPoseParameter(ModelHdr* model, const char* name) {
    if (!model) return 0;
    for (int i = 0; i < model->PoseParameterCount(); ++i) {
        const auto& pose = model->GetPoseParameter(i);
        if (_stricmp(pose.Name(), name) == 0) return i;
    }
    return -1;
}
bool animstate_pose_param_cache_t::Init(ModelHdr* model, const char* parameterName) {
    name = parameterName;
    index = LookupPoseParameter(model, name);
    if (index != -1) {
        index = std::clamp(index, 0, MAX_POSE_PARAMETERS);
        initialized = true;
    }
    return initialized;
}
float GetSequenceMoveDist(ModelHdr* model, int sequence, float* pose) {
    Vector3 motion;
    GetSequenceLinearMotion(model, sequence, pose, &motion);
    return motion.Length();
}
float GetSequenceCycleRate(ModelHdr* model, int sequence, float* pose) {
    const float duration = SequenceDuration(model, sequence, pose);
    return duration <= 0.0f ? 10.0f : 1.0f / duration;
}
} // namespace aw::csgo::sdk
