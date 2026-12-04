#pragma once
#include "aimbot_base.hpp"
#include "localmove.hpp"
#include "tracebullet.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include <cstddef>
#include <limits>

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
struct ReplicatedRecord;
class ReplicatedEnemyPlayer;

class LegitAimbot : public Module<LegitAimbot> {
public:
    virtual bool IsActive() = 0;
    virtual float GetBacktrackingTime() = 0;
};
extern LegitAimbot* g_legitbot;

namespace impl {
class LegitAimbot : public mod::LegitAimbot {
public:
    LegitAimbot();
    bool IsActive() override;
    float GetBacktrackingTime() override;
protected:
    void OnInit(CommonInit&);
    void OnRender(gfx::RenderFrame&);
    void OnPreMove(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void Aimbot(sdk::UserCmd*);
    void AntiAim(sdk::UserCmd*);
    void CreateMove_Weapon(sdk::UserCmd*);
    void Triggerbot(sdk::UserCmd*);
    void CalcSmoothDelta(EulerAngles& delta);
    bool AimAtTarget(sdk::CSPlayer* player, EulerAngles& angles, Vector3& point);
    bool GetTargetDirection(EulerAngles& angles);
    void GetAimPoints(sdk::CSPlayer* player, Vector3* points, int* count, ReplicatedRecord* record);
    bool ScanPlayerHitbox(const Vector3& start, const Vector3& direction, sdk::StudioHitbox* box,
                          Matrix3x4& transform, float spreadScale);
    int ScanPlayerHitboxes(const Vector3& start, const Vector3& direction, float spreadScale, bool selectedOnly);
    bool IsEnemyAiming(float* side);
    void SetViewAngles(sdk::UserCmd* command);
    void UpdateWeaponConfig(sdk::CSPlayer* player);
private:
    AimbotBase targeting;
    TraceBullet trace;
    int tickRate = 0;
    float tickScale = 0;
    Vector3 eyePosition, viewForward;
    EulerAngles viewAngles;
    EulerAngles recoilAngles;
    EulerAngles scaledRecoil;
    int targetIndex = 0;
    int previousTarget = -1;
    double switchTime = 0;
    double burstUntil = 0, aimUntil = 0, triggerStartTime = 0;
    EulerAngles previousRecoil, pendingRecoil;
    float curveFactor = 0;
    double nextPistolRelease = 0, firstShotDelay = 0;
    double aimStartTime = 0;
    int shots = 0;
    bool triggerHit, canAttack = false, primaryReady = false, fired = false;
    bool toggled = true;
    sdk::WeaponCSBase* activeWeapon = nullptr;
    sdk::WeaponCSBase* hitscanWeapon = nullptr;
    float field1196 = std::numeric_limits<float>::max(), side = 1;
    int directionMode = 0;
    double elapsed;
    PerfTimer timer;
    LocalPostMove* move;
    ReplicatedEnemyPlayer* hitPlayer = nullptr;
    float bodyUpdatePhase = 0;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(TraceBullet) == 1000);
static_assert(sizeof(LegitAimbot) == 0x4d8);
#endif
}
}
namespace aw {
template<> csgo::mod::LegitAimbot* ModuleWithFactory<csgo::mod::LegitAimbot>::CreateModule();
}
