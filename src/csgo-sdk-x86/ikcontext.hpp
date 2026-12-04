#pragma once
#include "mathlib.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
class ModelHdr;
struct StudioSequenceDesc;
struct BoneBitList { unsigned int bits[8]{}; };
class IKTarget {
public:
    bool IsActive();
    void SetAngles(const EulerAngles& angles);
    void SetNormal(const Vector3& normal);
    void SetPos(const Vector3& value);
    void SetPosWithNormalOffset(const Vector3& value, const Vector3& normal);
    int chain, type;
    char fields8[68];
    float height, floor;
    float radius;
    char fields88[4];
    float weight;
    Vector3 position;
    Quaternion orientation;
    char fields124[16];
    Vector3 traceStart;
    char fields152[188];
};
static_assert(sizeof(IKTarget) == 340);
class alignas(16) IKContext {
public:
    IKContext();
    ~IKContext();
    void Init(ModelHdr* model, const EulerAngles& angles, const Vector3& origin, float time, int frame, int mask);
    void AddDependencies(StudioSequenceDesc& desc, int sequence, float cycle, const float* pose, float weight);
    void CopyTo(IKContext* destination, const unsigned short* boneMap);
    static unsigned int __init_s_AddDependencies(), s_AddDependencies;
    static unsigned int __init_s_CopyTo(), s_CopyTo;
    void SolveDependencies(Vector3* positions, Quaternion* rotations, Matrix3x4* bones, BoneBitList& computed);
    void UpdateTargets(Vector3* positions, Quaternion* rotations, Matrix3x4* bones, BoneBitList& computed);
    IKTarget* Targets() { return targets; }
    int TargetCount() const { return targetCount; }
private:
    IKTarget targets[12];
    int targetCount;
    std::byte fields4084[124];
};

}
