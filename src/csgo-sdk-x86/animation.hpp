#pragma once
#include "bonesetup.hpp"
#include <string>
#include <vector>

namespace aw::csgo::sdk {
extern const int MAX_POSE_PARAMETERS;
extern const float CS_PLAYER_SPEED_RUN;

class UtlSymbol {
    unsigned short id;
};
static_assert(sizeof(UtlSymbol) == 2);

class UtlSymbolTable {
public:
    UtlSymbol AddString(const char* text);
    static unsigned int __init_m_AddString(), m_AddString;
};
unsigned int __init_g_LookupSequence(), __init_g_ActivityModifiersTable();
extern unsigned int g_LookupSequence, g_ActivityModifiersTable;
int LookupSequence(ModelHdr* model, const char* label);
extern float (__cdecl *RandomFloat)(float, float);
extern void (__cdecl *RandomSeed)(int);
extern int (__cdecl *RandomInt)(int, int);

struct animtaglookup_t {
    animtaglookup_t(int index, const char* name) : index(index), name(name) {}
    animtaglookup_t(const animtaglookup_t& other);
    int index;
    std::string name;
};
extern std::vector<animtaglookup_t> g_AnimTagLookupTable;
int IndexFromAnimTagName(const char* name);
float GetAnySequenceAnimTag(ModelHdr* model, int sequence, int tag, float fallback);
float GetFirstSequenceAnimTag(ModelHdr* model, int sequence, int tag, float start, float end);
int LookupPoseParameter(ModelHdr* model, const char* name);
struct animstate_pose_param_cache_t {
    bool Init(ModelHdr* model, const char* name);
    bool initialized;
    int index;
    const char* name;
};
void GetSequenceLinearMotion(ModelHdr* model, int sequence, float* pose, Vector3* motion);
float SequenceDuration(ModelHdr* model, int sequence, float* pose);
float GetSequenceMoveDist(ModelHdr* model, int sequence, float* pose);
float GetSequenceCycleRate(ModelHdr* model, int sequence, float* pose);
}
