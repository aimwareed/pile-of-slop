#include "localmovement.hpp"
#include "cheatsecurity.hpp"
#include "common_modules.hpp"
#include "replicated_gamestate.hpp"
#include "serverstate.hpp"
#include "replicated_player.hpp"
#include "../aw-core-x86/sincos.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/inferno.hpp"
#include "../csgo-sdk-x86/physicssurfaceprops.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <new>

namespace aw {
template<> csgo::mod::LocalMovement* ModuleWithFactory<csgo::mod::LocalMovement>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::LocalMovement();
}
}

namespace aw::csgo::mod::impl {
namespace {
constexpr float epsilon = std::numeric_limits<float>::epsilon();

bool hasGroundSpeedLimit(int moveType) {
    return moveType != 1 && moveType != 8 && moveType != 10;
}

void limitSpeed(float& forward, float& side, float limit) {
    const float lengthSqr = forward * forward + side * side;
    if (lengthSqr > limit * limit) {
        const float scale = limit / std::sqrt(lengthSqr);
        forward *= scale;
        side *= scale;
    }
}

float nonzeroDivisor(float value) {
    if (std::fabs(value) >= epsilon) return value;
    return value < 0 ? -epsilon : epsilon;
}

bool canJump(sdk::CSPlayer& player) {
    if (!player.IsAlive()) return false;
    if (player.Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) == 9) return true;
    if (!(player.Property<float>(player.__offset_GetWaterJumpTime()) <= 0.0f)) return false;
    if (player.Property<signed char>(sdk::BasePlayer::__prop_GetWaterLevel) >= 2) {
        const unsigned water = player.Property<unsigned char>(player.__offset_GetWaterType()) & 3u;
        return water == 1 || water == 2;
    }

    auto* ground = player.Property<sdk::BaseHandle>(player.__offset_GetGroundEntity()).Get();
    if (!ground) return false;
    auto& networkable = ground->networkable;
    if (networkable.vtable->entityIndex(&networkable) == 0 || !ground->IsA<sdk::BasePlayer>(true))
        return true;
    return ground->Property<sdk::BaseHandle>(ground->__offset_GetGroundEntity()).Get() != nullptr;
}
}

// The x86 constructor registers the callbacks before the random generator reads the clock.
LocalMovement::LocalMovement() : random((RegisterCallbacks(), SimpleRandomBase<SimpleRandomBase64>{})) {}

void LocalMovement::RegisterCallbacks() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -100000, CallbackFlags::Default, &LocalMovement::OnPreMoveStart);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &LocalMovement::OnPreMove);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &LocalMovement::OnPostMove);
    system->RegisterCallback(this, -10, CallbackFlags::Default, &LocalMovement::OnServerStateRequest);
}

void LocalMovement::OnPreMove(LocalPreMove& move) {
    if (!sdk::IsLocalPlayerAlive()) return;
    if (duckNextTick) {
        if (move.player->IsOnGround()) move.command->buttons |= 4;
        duckNextTick = false;
    }
    if (stopNextTick) {
        ApplyAutoStop(move);
        stopNextTick = false;
    }
    if (g_menuMisc->IsMasterEnabled()) UpdateJumpInput(move, canJump(*move.player));
}

void LocalMovement::UpdateJumpInput(LocalPreMove& move, bool canJump) {
    constexpr int jump = 2, duck = 4;
    auto& buttons = move.command->buttons;
    const int mode = g_menuMiscMovement->autoJump->GetValue();
    if (mode == 1) {
        if (!canJump || jumped) buttons &= ~jump;
        jumped = canJump && (buttons & jump);
        if (jumped) lastJumpCommand = move.commandNumber;
        if ((g_cheatSecurity->IsAntiSMAC() || g_cheatSecurity->IsAntiUntrustedValveDS()) &&
            move.commandNumber == lastJumpCommand + 2)
            buttons |= jump;
    } else if (mode == 2 && (buttons & jump)) {
        buttons &= ~jump;
        if (jumpCount == 0 && canJump) {
            jumpDelay = random.Int(0, 100) < 30 ? 1 : 0;
            jumpCount = random.Int(2, 5);
        }
        if (jumpCount > 0) {
            if (jumpDelay > 0) {
                --jumpDelay;
            } else {
                buttons |= jump;
                jumpDelay = random.Int(1, 2);
                --jumpCount;
            }
        }
    }

    if (g_menuMiscMovement->duckJump->GetValue() && (move.input->buttons & jump) && !canJump)
        buttons |= duck;
    if (g_menuMiscMovement->fastDuck->GetValue() &&
        !g_cheatSecurity->IsAntiSMAC() && !g_cheatSecurity->IsAntiUntrustedValveDS())
        buttons |= 0x400000;
    AutoJumpBug(move);
}

float LocalMovement::GetMoveSpeed() { return moveSpeed; }

bool LocalMovement::IsWalking(sdk::CSPlayer* player) {
    return player->IsOnGround() && player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) == 2;
}

void LocalMovement::AutoStopNextTick(bool stop, bool duck) {
    stopNextTick = stop;
    duckNextTick = duck;
}

void LocalMovement::RequestSpeedBurst() {
    speedBurstRequested = true;
}

void LocalMovement::OnServerStateRequest(ServerStateEarlyRequest& event) {
    bool requestBurst = speedBurstRequested;
    speedBurstRequested = false;
    auto* server = event.server;
    if (g_menuMiscMovement->burstEnabled->GetValue()) {
        server->GetRequestData()->processingTicks.Min(server->GetMaxUserCmdProcessTicks());
        if (g_input->IsButtonDown(g_menuMiscMovement->burstKey->GetValue())) requestBurst = true;
    }
    if (requestBurst) server->GetRequestData()->burst.Min(server->GetTicksAllowedForProcessing());
}

void LocalMovement::OnPreMoveStart(LocalPreMove& move) {
    UpdateParameters(move);
}

void LocalMovement::UpdateParameters(LocalPreMove& move) {
    auto* player = move.player;
    wasOnGround = player->IsOnGround();
    moveType = player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType);
    player->EstimateAbsVelocity(velocity);
    planarSpeed = velocity.Length2D();

    auto* active = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    moveSpeed = active ? reinterpret_cast<sdk::WeaponCSBase*>(active)->GetMaxSpeed() : 250.0f;
    const int buttons = move.command->buttons;
    const int flags = player->Property<int>(sdk::BasePlayer::__prop_GetFlags);
    if (!(buttons & 4) && !player->Property<bool>(sdk::BasePlayer::__prop_IsDucking) &&
        !(flags & 2) && (buttons & 0x20000)) {
        const float walkSpeed = 0.52f * moveSpeed;
        if (player->Property<Vector3>(player->__offset_GetVelocity()).Length() < walkSpeed + 25.0f)
            moveSpeed = walkSpeed;
    }
    if (!hasGroundSpeedLimit(moveType)) return;
    auto* surface = player->Property<sdk::SurfaceData*>(sdk::BasePlayer::m_surfaceData);
    float scale = surface ? surface->maxSpeedFactor : 1.0f;
    if (flags & 1) scale *= player->Property<float>(sdk::CSPlayer::__prop_GetVelocityModifier);
    moveSpeed *= scale;
    const float stamina = player->Property<float>(sdk::CSPlayer::__prop_GetStamina);
    if (stamina > 0.0f) {
        const float factor = std::clamp(1.0f - stamina * 0.01f, 0.0f, 1.0f);
        moveSpeed *= factor * factor;
    }
}

void LocalMovement::GetViewAnglesMoveVectors(const EulerAngles& view, Vector3& forward, Vector3& right) {
    view.Vectors(&forward, &right, nullptr);
    for (auto* axis : {&forward, &right}) {
        const float scale = 1.0f / (axis->Length2D() + epsilon);
        axis->x *= scale;
        axis->y *= scale;
        axis->z = 0;
    }
}

void LocalMovement::ScaleStrafe(LocalMoveBase& move, float speed) {
    auto& command = *move.command;
    float sine, cosine;
    SinCos(std::atan2(command.forwardMove, command.sideMove), &sine, &cosine);
    command.forwardMove = sine * speed;
    command.sideMove = cosine * speed;
}

bool LocalMovement::FixMovement(LocalMoveBase& move) {
    auto& command = *move.command;
    const auto& view = command.viewAngles;
    if (move.moveAngles.pitch == view.pitch && move.moveAngles.yaw == view.yaw && move.moveAngles.roll == view.roll)
        return false;

    float forwardMove = command.forwardMove, sideMove = command.sideMove;
    if (hasGroundSpeedLimit(moveType)) limitSpeed(forwardMove, sideMove, moveSpeed);
    Vector3 forward, right;
    GetViewAnglesMoveVectors(move.moveAngles, forward, right);
    float x = forward.x * forwardMove + right.x * sideMove;
    float y = forward.y * forwardMove + right.y * sideMove;
    const float length = std::sqrt(x * x + y * y);
    const float speed = std::fmin(length, moveSpeed);
    const float inverse = 1.0f / (length + epsilon);
    x *= inverse;
    y *= inverse;

    GetViewAnglesMoveVectors(view, forward, right);
    const float det = forward.x * right.y - right.x * forward.y;
    const float side = (forward.x * y - forward.y * x) / nonzeroDivisor(det);
    forwardMove = (x - side * right.x) / nonzeroDivisor(forward.x) * speed;
    sideMove = side * speed;
    if (hasGroundSpeedLimit(moveType)) limitSpeed(forwardMove, sideMove, moveSpeed);
    const Vector3 corrected{forwardMove * forward.x + sideMove * right.x, forwardMove * forward.y + sideMove * right.y, 0};
    const float newSpeed = std::fmin(corrected.Length2D(), moveSpeed);
    if (view.roll != 0) {
        const bool lostSpeed = move.player->IsOnGround() ? newSpeed < speed - 5.0f
                                                         : newSpeed < speed && newSpeed < 30.0f;
        if (lostSpeed) {
            command.viewAngles.roll = 0;
            return FixMovement(move);
        }
    }
    command.forwardMove = forwardMove;
    command.sideMove = sideMove;
    move.moveAngles = view;
    return true;
}

bool LocalMovement::CounterStrafe(LocalMoveBase& move) {
    if ((!move.player->IsOnGround() && std::fabs(velocity.z) > 100.0f) || planarSpeed <= 0.1f) return false;
    move.moveAngles.yaw = velocity.YawAngle();
    move.command->sideMove = 0;
    if (move.player->IsOnGround()) {
        move.command->forwardMove = -0.0009765625f;
    } else {
        float acceleration = sdk::sv_airaccelerate->SilentGetFloat() * sdk::GlobalVars::Client().interval_per_tick
                           * move.player->Property<float>(sdk::BasePlayer::m_surfaceFriction);
        if (acceleration <= 0) acceleration = 1;
        move.command->forwardMove = std::max(-planarSpeed / acceleration, -sdk::cl_forwardspeed->SilentGetFloat());
    }
    FixMovement(move);
    move.fields44[0] = 1;
    return true;
}

void LocalMovement::ApplyAutoStop(LocalMoveBase& move) {
    auto* player = move.player;
    if (player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) != 2) return;
    const auto& settings = *g_menuRageAccuracy;
    const auto category = settings.automate->effectiveCategory;
    if (!settings.inAir[category]->GetValue() && ((move.input->buttons & 2) || !player->IsOnGround())) return;
    if (!settings.inMolotov[category]->GetValue()) {
        auto* list = sdk::ClientEntityList::Get();
        for (int i = 1; i <= list->vtable->getHighestEntityIndex(list); ++i) {
            auto* entity = list->vtable->getClientEntity(list, i);
            if (!entity || !entity->IsBaseClass(sdk::Inferno::__table_DT_Inferno, false)) continue;
            auto* owner = entity->Property<sdk::BaseHandle>(sdk::BaseEntity::__prop_GetOwnerEntity).Get();
            if ((player->IsEnemyTo(owner) || owner == player) && static_cast<sdk::Inferno*>(entity)->IsTouching(player))
                return;
        }
    }
    const float desired = settings.slowWalk[category]->GetValue() ? 0.3f * moveSpeed : 0.0f;
    if (planarSpeed <= desired + 1.0f && move.IsInputMoving()) ScaleStrafe(move, desired);
    else CounterStrafe(move);
}

bool LocalMovement::FixMovementButtons(LocalMoveBase& move) {
    auto* local = g_replicatedState->GetLocalPlayer();
    if (!local || move.player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) != 2) return false;
    auto& command = *move.command;
    const int previous = command.buttons;
    const float speed = local->animation.speedAsWalk;
    if (g_menuMisc->IsMasterEnabled() && g_menuMiscMovement->slideWalk->GetValue()) {
        Vector3 forward, right;
        EulerAngles{0, command.viewAngles.yaw, 0}.Vectors(&forward, &right, nullptr);
        const float side = right.Dot(local->animation.direction);
        const float along = forward.Dot(local->animation.direction);
        if (speed >= 0.73f) {
            if (side < -0.63f) command.buttons = (command.buttons & ~0x600) | 0x400;
            if (side > 0.63f) command.buttons = (command.buttons & ~0x600) | 0x200;
        }
        if (speed >= 0.645f) {
            if (along < -0.55f) command.buttons = (command.buttons & ~0x18) | 8;
            if (along > 0.55f) command.buttons = (command.buttons & ~0x18) | 16;
        }
    } else if (speed >= 0.73f) command.buttons &= ~0x618;
    else if (speed >= 0.645f) command.buttons &= ~0x18;
    return previous != command.buttons;
}

void LocalMovement::OnPostMove(LocalPostMove& move) {
    if (sdk::IsLocalPlayerAlive() && g_menuMisc->IsMasterEnabled() &&
        g_input->IsButtonDownFiltered(g_menuMiscMovement->edgeJump->GetValue()) && wasOnGround && !move.player->IsOnGround())
        move.command->buttons |= 2;
}

void LocalMovement::AutoJumpBug(LocalPreMove& move) {
    if (!g_input->IsButtonDownFiltered(g_menuMiscMovement->autoJumpBug->GetValue())) return;
    auto* collision = move.player->vtable->getCollideable(move.player);
    const auto& origin = move.player->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
    sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(move.player), 8);
    const auto trace = sdk::TraceHull(origin, {origin.x, origin.y, origin.z - 11.0f},
        collision->vtable->mins(collision), collision->vtable->maxs(collision), 0x201400b, filter.GetBase());
    move.command->buttons = (move.command->buttons & ~6) | (trace.DidHit() ? 2 : 4);
}
}
