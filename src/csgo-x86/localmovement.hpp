#pragma once
#include "localmove.hpp"
#include "../aw-core-x86/simplerandom.hpp"

namespace aw::csgo::mod { struct ServerStateEarlyRequest; }
namespace aw::csgo::mod::impl {
class LocalMovement : public mod::LocalMovement {
public:
    LocalMovement();
    void ApplyAutoStop(LocalMoveBase&) override;
    void ScaleStrafe(LocalMoveBase&, float speed) override;
    bool CounterStrafe(LocalMoveBase&) override;
    bool FixMovement(LocalMoveBase&) override;
    bool FixMovementButtons(LocalMoveBase&) override;
    bool IsWalking(sdk::CSPlayer*) override;
    void AutoStopNextTick(bool stop, bool duck) override;
    float GetMoveSpeed() override;
    void RequestSpeedBurst() override;
protected:
    void GetViewAnglesMoveVectors(const EulerAngles&, Vector3& forward, Vector3& right);
    void UpdateParameters(LocalPreMove&);
    void OnPreMoveStart(LocalPreMove&);
    void OnPreMove(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void OnServerStateRequest(ServerStateEarlyRequest&);
    void AutoJumpBug(LocalPreMove&);

private:
    void RegisterCallbacks();
    void UpdateJumpInput(LocalPreMove&, bool canJump);
    void ApplyServerJumpInput(LocalPreMove&);
    void ApplyFastDuckInput(LocalPreMove&);
    int field8 = 0;
    bool wasOnGround = false;
    int moveType = 2;
    float moveSpeed = 250;
    Vector3 velocity;
    float planarSpeed = 0;
    bool stopNextTick = false, duckNextTick = false;
    int lastJumpCommand = -1;
    bool jumped = false;
    int jumpDelay = 0, jumpCount = 0;
    SimpleRandomBase<SimpleRandomBase64> random;
    bool speedBurstRequested = false;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(LocalMovement) == 0x60);
#endif
}

namespace aw {
template<> csgo::mod::LocalMovement* ModuleWithFactory<csgo::mod::LocalMovement>::CreateModule();
}
