#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/usercmd.hpp"

namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::mod {
struct LocalMoveBase {
    sdk::CSPlayer* player;
    sdk::UserCmd* command;
    int commandNumber;
    sdk::UserCmd* input;
    EulerAngles inputAngles, moveAngles;
    bool sendPacket;
    bool burstMove;
    bool restorePreMove, suppressAnimationUpdate;
    char fields44[4];
    bool IsInputMoving();
};
struct LocalPreMove : TypedObject<LocalPreMove, CallbackVars>, LocalMoveBase {};
struct LocalPostMove : TypedObject<LocalPostMove, CallbackVars>, LocalMoveBase {
    bool canAttack, primaryReady, secondaryReady, fired;
    float nextAttackTime;
    Vector3 eyePosition;
    bool IsFiring();
};
struct LocalFinishMove : TypedObject<LocalFinishMove, CallbackVars>, LocalMoveBase {
    bool isFiring, canAttack, primaryReady, secondaryReady, fired;
    float nextAttackTime;
    Vector3 eyePosition;
};

class LocalMovement : public Module<LocalMovement> {
public:
    virtual void ApplyAutoStop(LocalMoveBase&) = 0;
    virtual void ScaleStrafe(LocalMoveBase&, float) = 0;
    virtual bool CounterStrafe(LocalMoveBase&) = 0;
    virtual bool FixMovement(LocalMoveBase&) = 0;
    virtual bool FixMovementButtons(LocalMoveBase&) = 0;
    virtual bool IsWalking(sdk::CSPlayer*) = 0;
    virtual void AutoStopNextTick(bool, bool) = 0;
    virtual float GetMoveSpeed() = 0;
    virtual void RequestSpeedBurst() = 0;
};
enum class SwitchAntiAim : int;
class RageAntiAim : public Module<RageAntiAim> {
public:
    virtual bool IsFakeDucking() = 0;
    virtual bool IsFakeDucking(sdk::CSPlayer*, int) = 0;
    virtual bool CheckCondition(sdk::CSPlayer*, int, bool) = 0;
    virtual bool IsDesyncEnabled() = 0;
    virtual void SwitchAntiAimSide(SwitchAntiAim side) = 0;
    virtual bool IsFakeExposeActive() = 0;
    virtual void ApplyMicroMovementNextTick() = 0;
};
extern LocalMovement* g_localMovement;
extern RageAntiAim* g_antiaim;
}
