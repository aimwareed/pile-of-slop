#pragma once

#include "aimbot_base.hpp"
#include "tracehitchance.hpp"
#include "../csgo-sdk-x86/basehandle.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include "../aw-core-x86/vector3.hpp"
#include <cstddef>
#include <limits>

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::sdk { class CSPlayer; struct StudioHitbox; }
namespace aw::csgo::mod {
class ReplicatedEnemyPlayer; class TraceKnifeAttack;
struct ReplicatedRecord; struct LocalPreMove; struct LocalPostMove; struct LocalFinishMove;
struct ServerStateEarlyRequest; struct EnemyAttackCheckRequest;
}

namespace aw::csgo::mod::impl {

struct RageTargetEntry {
    sdk::CSPlayer* player;
    float score;
};

// Enumerators and member names are inferred from the scan and its callers.
enum class RageTargetResult : int { Hit, InsufficientAccuracy, InsufficientDamage, Miss };
struct RageTargetInfo {
    RageTargetResult result = RageTargetResult::Miss;
    sdk::CSPlayer* player{};
    ReplicatedEnemyPlayer* replica{};
    ReplicatedRecord* record{};
    sdk::StudioHitbox* hitbox{};
    Vector3 point;
    float damage{}, hitChance{};
    int hitGroup{};
    bool overlap{};
};

class RageAimbot : public mod::RageAimbot {
public:
    RageAimbot();
    bool IsActive(LocalMoveBase* move) override;
    bool IsAiming() override;
    bool IsCustomFireMode() override;
    bool IsAllowedFireMode();
    int GetFireTickBase() override;
    int GetFireServerTick() override;
    TraceHitChance* GetHitChance() override;
protected:
    void OnPreMove(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void OnLateMove(LocalPostMove&);
    void OnFinishMove(LocalFinishMove&);
    void OnServerStateRequest(ServerStateEarlyRequest&);
    void OnEnemyAttackRequest(EnemyAttackCheckRequest&);
    void RunLuaCallbacks();
    void PerformAutoPeek(LocalPreMove&);
    void PostAimHitscan(LocalPostMove&, sdk::WeaponCSBase*);
    bool ProcessAimHitscan(LocalPostMove&, sdk::WeaponCSBase*);
    bool ProcessAimKnife(LocalPostMove&, TraceKnifeAttack&);
    void OnWeaponFire(LocalPostMove&, sdk::WeaponCSBase*);
    void SortTargetList(LocalPostMove&, RageTargetEntry* first, RageTargetEntry* last);
    void PreAimHitscan(LocalPostMove&, sdk::WeaponCSBase*);
    RageTargetResult TraceTargets(LocalPostMove&);
    RageTargetResult TraceSingleTarget(LocalPostMove&, sdk::CSPlayer*, ReplicatedEnemyPlayer*);
    void TraceTargetHitbox(LocalPostMove&, RageTargetInfo&, ReplicatedRecord*, int, bool, bool, bool);
    void TraceTargetHitboxInternal(LocalPostMove&, RageTargetInfo&, ReplicatedRecord*, int, bool&, bool&);
    void PredictFireServerState(LocalPostMove&);
    void ApplyFireModeRequest(LocalMoveBase&, bool);
    bool CheckMinDamage(LocalPostMove&, sdk::CSPlayer*, float damage, float distance);
    ReplicatedRecord* GetPredictedRecord(LocalPostMove&, sdk::CSPlayer*, ReplicatedEnemyPlayer*);
    ReplicatedRecord* GetPriorityRecord(LocalPostMove&, sdk::CSPlayer*, ReplicatedEnemyPlayer*);
    void FindAutoPeekDestination(sdk::CSPlayer*, Vector3& destination);
    bool IsAutoPeekReturning() override;
    void OnRender(gfx::RenderFrame& frame);
    void DrawDoubleFireIndicator(gfx::RenderFrame& frame);
    void DrawStatusBar(gfx::RenderFrame& frame, const char* label, float x, float y,
                       float width, float height, float fill, float marker);
private:
    friend class RageAntiAim;
    void AdjustShotTimeRequests();
    // Field names are inferred from the queries and the indicator labels.
    AimbotBase targeting;
    std::byte fields9[6];
    bool hasTarget = false, aiming = false, logShot = false;
    RageTargetInfo selectedTarget;
    bool probing = false;
    sdk::BaseHandle lockedTarget, lastTarget;
    TraceHitChance hitChance;
    bool scopeRequested = false, stopRequested = false;
    std::byte field106{};
    bool doubleFire = false;
    float burstInterval = 0;
    int burstCount = 0;
    bool defensiveFire = false, hideShots = false;
    std::byte fields118[2];
    int indicatorTicks = 0;
    double fireModeRequestTime = 0;
    float maxViewDelta = std::numeric_limits<float>::max();
    bool viewDeltaLimited = false;
    EulerAngles lastCommandAngles;
    sdk::BaseHandle luaTarget;
    std::byte fields160[4]{};
    bool peekActive = false, peekKeyDown = false;
    int peekState = 0;
    Vector3 peekOrigin;
    bool returning = false;
    std::byte fields185[11]{};
    float peekStartTime = 0;
    int fireTickBase = -1, fireServerTick = -1;
};
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(TraceHitChance) == 24);
static_assert(sizeof(RageTargetInfo) == 48 && offsetof(RageTargetInfo, overlap) == 44);
static_assert(sizeof(RageAimbot) == 208);
#endif
}

namespace aw {
template<> csgo::mod::RageAimbot* ModuleWithFactory<csgo::mod::RageAimbot>::CreateModule();
}
