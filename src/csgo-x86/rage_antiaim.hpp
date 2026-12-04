#pragma once
#include "localmove.hpp"
#include "tracehidedirection.hpp"
#include <cstddef>

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::ui { class AntiAimSelection; }
namespace aw::csgo::hk { struct GameEvent; struct SendNetMsg; }
namespace aw::csgo::mod { struct ServerStateEarlyRequest; }
namespace aw::csgo::mod::impl {
struct TraceWall {
    HideDirection side;
    Vector3 start, end;
    bool reached;
    int damage;
};
static_assert(sizeof(TraceWall) == 36);

class RageAntiAim : public mod::RageAntiAim {
public:
    RageAntiAim();
    bool IsFakeDucking() override;
    bool IsFakeDucking(sdk::CSPlayer* player, int buttons) override;
    bool CheckCondition(sdk::CSPlayer* player, int buttons, bool useConditions) override;
    bool IsDesyncEnabled() override;
    void SwitchAntiAimSide(SwitchAntiAim side) override;
    bool IsFakeExposeActive() override;
    void ApplyMicroMovementNextTick() override;
    void OnEnemyAttack(const Vector3&, const Vector3&);
    void OnEnemyHit();
protected:
    void ApplyAngles(LocalPostMove&);
    void ApplyAntiAim(LocalPostMove&, ui::AntiAimSelection*);
    void ApplyBackward(LocalPostMove&, ui::AntiAimSelection*);
    void ApplyDesync(LocalPostMove&, ui::AntiAimSelection*);
    void ApplyDesyncJitter(LocalPostMove&, ui::AntiAimSelection*);
    void ApplyFakeDuck(LocalPreMove&);
    void ApplyPitch(LocalPostMove&);
    void ApplySpinbot(LocalPostMove&, ui::AntiAimSelection*);
    bool ApplyFakeExpose(LocalPostMove&, HideDirection, float yaw);
    bool AttackerShootPosition(sdk::CSPlayer*, Vector3&);
    bool FindAtTarget(LocalPostMove&, sdk::CSPlayer**);
    bool AutoDirToTargets(LocalPostMove&);
    bool AutoDirToWalls(LocalPostMove&, HideDirection&);
    bool ProcessTraceWall(TraceWall&, sdk::CSPlayer*, Vector3 attackerEye, Vector3 direction, HideDirection);
    void OnPreMove(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void OnLateMove(LocalPostMove&);
    void OnServerStateRequest(ServerStateEarlyRequest&);
    void OnGameEvent(hk::GameEvent&);
    void OnSendNetMsg(hk::SendNetMsg&);
    void OnRender(gfx::RenderFrame& frame);
    void RenderFakeExposeBar(gfx::RenderFrame& frame);
private:
    // Member names are inferred from the callbacks. The factory allocates 0x5c bytes.
    float jitterSign = 1, spinYaw = 0;
    HideDirection side = HideDirection::None;
    int field20 = 0;
    float duckAmount = 0;
    bool field28 = true, fakeDucking = false;
    int field32 = -1, field36 = 0;
    bool field40 = false, jitterSide = false;
    int exposeTicks = 0;
    bool exposeToggled = false;
    float exposeFraction = -1;
    bool exposeActive = false;
    float lastShotTime = 0;
    Vector3 lastShotEye;
    bool microMovementNextTick = false;
    int microMovementPhase = 0;
    float pendingForwardMove = 0;
    enum class DropCommandState : int { Idle, WaitingForMove, Reissuing };
    DropCommandState dropCommand = DropCommandState::Idle;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(RageAntiAim) == 92);
#endif
}

namespace aw {
template<> csgo::mod::RageAntiAim* ModuleWithFactory<csgo::mod::RageAntiAim>::CreateModule();
}
