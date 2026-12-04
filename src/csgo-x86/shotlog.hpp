#pragma once
#include "../aw-core-x86/circularbuffer.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <array>
#include <cstddef>

namespace aw { class Matrix3x4; }
namespace aw::csgo::hk { struct GameEvent; struct PostNetworkDataReceived; struct PlayerPostDataUpdate; }
namespace aw::csgo::sdk { class GameEvent; struct StudioHitbox; struct StudioHitboxSet; }
namespace aw::csgo::mod {
struct LocalFinishMove;
struct ShotLog {
    int targetIndex = -1;
    float simulationTime = 0, recordTimeDelta = 0, hitChance = 0;
    sdk::StudioHitbox* hitbox = nullptr;
    int resolveIndex = 0;
    bool safePoint = false;
    Vector3 shotOrigin, direction;
    float spread = 0;
    int serverTick = 0, commandNumber = 0, predictedDamage = 0, predictedGroup = 0;
    int fireTick = -1, serverShotTick = 0;
    int damage = 0, health = 0, hitGroup = -1;
    bool acknowledgedHit = false, hasImpact = false;
    Vector3 furthestImpact;
    float furthestDistanceSqr = 0;
    CircularBuffer<Vector3, 8> impacts{};
    bool processed = false;
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(ShotLog) == 216 && offsetof(ShotLog, processed) == 212);
#endif

class ShotAnalysis : public Module<ShotAnalysis> {
public:
    virtual CircularBuffer<ShotLog, 32>& GetLogs() = 0;
    virtual ShotLog* GetLastShot(bool pending) = 0;
};
extern ShotAnalysis* g_shotAnalysis;
namespace impl {
class ShotAnalysis : public mod::ShotAnalysis {
public:
    ShotAnalysis();
    CircularBuffer<ShotLog, 32>& GetLogs() override;
    ShotLog* GetLastShot(bool pending) override;
private:
    void OnGameEvent(hk::GameEvent&);
    void OnPostNetworkData(hk::PostNetworkDataReceived&);
    void OnPostDataUpdate(hk::PlayerPostDataUpdate&);
    void OnFinishMove(LocalFinishMove&);
    void LogOtherShot(sdk::GameEvent*, int attacker, int victim);
    void LogLocalShot(ShotLog*);
    float ShotDistanceToHitboxes(ShotLog*, sdk::StudioHitboxSet*, Matrix3x4*);

    unsigned int field8{};
    CircularBuffer<ShotLog, 32> logs{};
    Vector3 networkOrigin, networkPunch;
    int tickBase = 0, acknowledgedCommand = 0;
    float lastShotTime = 0;
    int lastShotServerTick = 0;
    std::array<Vector3, 64> origins{}, punches{};
};
#if INTPTR_MAX == INT32_MAX
static_assert(sizeof(ShotAnalysis) == 0x2138);
#endif
}
}
namespace aw {
template<> csgo::mod::ShotAnalysis* ModuleWithFactory<csgo::mod::ShotAnalysis>::CreateModule();
}
