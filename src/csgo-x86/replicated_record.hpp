#pragma once
#include "replicated_player.hpp"
#include "replicated_gamestate.hpp"
#include "serverstate.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include <algorithm>
#include <cstddef>

namespace aw { class EulerAngles; }
namespace aw::csgo::sdk { class CSPlayer; class UserCmd; }
namespace aw::csgo::mod {
struct ReplicatedRecord {
    alignas(16) std::array<Matrix3x4, 256> matrices[4];
    int flags;
    float simulationTime, serverTime;
    std::byte fields49164[4];
    double realTime;
    Vector3 origin;
    Vector3 fields49188, velocity;
    int playerFlags;
    EulerAngles eyeAngles;
    float duckAmount;
    int resolveCase;
};
static_assert(sizeof(ReplicatedRecord) == 49248);
class ReplicatedRecordList;
struct ReplicatedRecordIterator {
    bool operator!=(const ReplicatedRecordIterator&) const;
    ReplicatedRecord* operator*();
    const ReplicatedRecordIterator& operator++();
    ReplicatedRecordList* list;
    unsigned index;
};
class ReplicatedRecordList {
public:
    explicit ReplicatedRecordList(ReplicatedPlayer* owner)
        : owner(owner), first{this, 32}, last{this, 32} {}
    ReplicatedRecord* Newest();
    ReplicatedRecord* NewestValid();
    ReplicatedRecord* OldestValid();
    void CalcTargetTimeRange(float& low, float& high);
    template<bool First> ReplicatedRecordIterator Iterator();
    ReplicatedRecordIterator begin(), end();
    ReplicatedRecord* FindNoCheck(float time);
    bool IsIterationValid(ReplicatedRecord* previous, ReplicatedRecord* current);
    unsigned Size() const { return std::min(count, 32u); }
    ReplicatedRecord& FromNewest(unsigned index) { return records[(count - 1 - index) & 31]; }
    ReplicatedRecord records[32]{};
    unsigned count = 0;
    std::byte fields1575940[12];
    ReplicatedPlayer* owner;
    ReplicatedRecordIterator first, last;
    float cachedTimeBase = 0, cachedServerTime = 0;
};
class ReplicatedEnemyPlayer : public ReplicatedPlayer {
public:
    explicit ReplicatedEnemyPlayer(sdk::CSPlayer*);
    ReplicatedType GetType() override;
    EulerAngles& GetAbsAngles() override;
    EulerAngles& GetEyeAngles() override;
    std::array<float, 24>& GetPoseParams() override;
    ReplicatedAnimLayers& GetAnimLayers() override;
    void AnimLayerUpdate(int, sdk::RecvProxyData*) override;
    void PostDataUpdate(sdk::DataUpdateType) override;
    bool PostDataUpdateStart() override;
    void PostDataUpdateEnd() override;
    void GroundAccelLinearFracUpdate(hk::GroundAccelLinearFracLastTime&);
    void UpdateResolveRecord(ReplicatedRecord*);
    void OnShotFire(struct ShotLog*), OnShotAck(struct ShotLog*);
    ReplicatedRecord* PredictRecord(int ticks);

    float simulationTime = 0, lastNetworkTime = 0;
    int networkTick = 0, lastServerTick = 0;
    float simulationDelta = 0;
    ReplicatedRecordList history;
private:
    bool SimulateDataUpdate(), IsResolverEnabled();
    void SimulateAnimState(bool), ResolveState(), ResolveDefaultState(), OverrideNetworkedState();
    void SetupResolveCase(int);
    ReplicatedRecord prediction;
    EulerAngles networkAngles;
    float networkLowerBodyYaw, groundAccelTime = 0;
    EulerAngles centerEye, leftEye, rightEye;
    ReplicatedAnimState left, right, predictedAnimation;
    std::array<float, 3> layerErrors{};
    std::array<int, 3> cases{};
    int resolveCase = 0, shotIndex = 0;
    float shotTimeout = 0;
    EulerAngles modelAngles, eyeAngles;
    std::array<float, 24> pose{};
    ReplicatedAnimLayers layers{};
    SimpleRandomBase<SimpleRandomBase64> random;
};

extern ReplicatedGameState* g_replicatedState;
}
