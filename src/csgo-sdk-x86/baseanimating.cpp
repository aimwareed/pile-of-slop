#include "baseplayer.hpp"
#include "bonesetup.hpp"

namespace aw::csgo::sdk {
RecvTable* BaseAnimating::__init_DT_BaseAnimating() { return GetRecvTableInternal(0xd4cb6b67); }
RecvTable* BaseAnimating::__table_DT_BaseAnimating = __init_DT_BaseAnimating();
int BaseAnimating::__init_GetHitboxSet() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0x8a44248f); }
int BaseAnimating::__prop_GetHitboxSet = __init_GetHitboxSet();
unsigned int BaseAnimating::m_AnimLayers = __init_m_AnimLayers();
unsigned int BaseAnimating::m_GetModelPtr = __init_m_GetModelPtr();
unsigned int BaseAnimating::m_GetSequenceActivity = __init_m_GetSequenceActivity();

namespace {
struct LayerList {
    AnimationLayer* data;
    int capacity, growSize, count;
};
LayerList& layerList(BaseAnimating* entity) {
    return *reinterpret_cast<LayerList*>(reinterpret_cast<char*>(entity) + BaseAnimating::m_AnimLayers);
}
}
int BaseAnimating::__offset_GetPlaybackRate() {
    static int offset;
    if (!offset) offset = GetDataMapOffset(vtable->getPredDescMap(this), 0x6370d409);
    return offset;
}
AnimationLayer* BaseAnimating::GetAnimLayer(int index) {
    auto& layers = layerList(this);
    if (index >= layers.count) return nullptr;
    return layers.data + index;
}
Activity BaseAnimating::GetLayerActivity(int index) {
    using GetSequenceActivity = Activity (__thiscall *)(BaseAnimating*, int);
    return reinterpret_cast<GetSequenceActivity>(m_GetSequenceActivity)(this, layerList(this).data[index].sequence);
}
ModelHdr* BaseAnimating::GetModelPtr() {
    using GetModelPtr = ModelHdr* (__thiscall *)(BaseAnimating*);
    return reinterpret_cast<GetModelPtr>(m_GetModelPtr)(this);
}
StudioHdr* BaseAnimating::GetStudioHdr() {
    auto* model = GetModelPtr();
    return model ? model->studio : nullptr;
}
StudioHitboxSet* BaseAnimating::GetHitboxes() {
    auto* hdr = GetStudioHdr();
    if (!hdr) return nullptr;
    const int index = *reinterpret_cast<int*>(reinterpret_cast<char*>(this) + __prop_GetHitboxSet);
    if (index < 0 || index >= hdr->hitboxSetCount) return nullptr;
    auto* sets = reinterpret_cast<StudioHitboxSet*>(reinterpret_cast<char*>(hdr) + hdr->hitboxSetOffset);
    return &sets[index];
}
StudioHitbox* BaseAnimating::GetHitbox(int index) {
    auto* set = GetHitboxes();
    if (!set || index < 0 || index >= set->count) return nullptr;
    auto* boxes = reinterpret_cast<StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
    return &boxes[index];
}
StudioHitbox* BaseAnimating::GetHitboxByGroup(int group) {
    auto* set = GetHitboxes();
    if (set) {
        for (int i = 0; i < set->count; ++i) {
            auto* box = GetHitbox(i);
            if (box && box->group == group) return box;
        }
    }
    return nullptr;
}

int BaseAnimating::__init_GetAttachment() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0x29938bae) + 148; }
int BaseAnimating::__prop_GetAttachment = __init_GetAttachment();
int BaseAnimating::__init_GetCachedBoneData() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0x29938bae) + 116; }
int BaseAnimating::__prop_GetCachedBoneData = __init_GetCachedBoneData();
int BaseAnimating::__init_GetCycle() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0x1317129d); }
int BaseAnimating::__prop_GetCycle = __init_GetCycle();
int BaseAnimating::__init_GetModelScale() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0xa8e5943c); }
int BaseAnimating::__prop_GetModelScale = __init_GetModelScale();
int BaseAnimating::__init_GetModelScaleType() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0xa3ee3abb); }
int BaseAnimating::__prop_GetModelScaleType = __init_GetModelScaleType();
int BaseAnimating::__init_GetPoseParameter() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0x65c61d39); }
int BaseAnimating::__prop_GetPoseParameter = __init_GetPoseParameter();
int BaseAnimating::__init_GetSequence() { return GetRecvPropOffset(__table_DT_BaseAnimating, 0xe2ab8734); }
int BaseAnimating::__prop_GetSequence = __init_GetSequence();
} // namespace aw::csgo::sdk
