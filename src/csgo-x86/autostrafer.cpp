#include "autostrafer.hpp"
#include "common_modules.hpp"
#include "replicated_movement.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <cmath>

namespace aw {
template<> csgo::mod::AutoStrafer* ModuleWithFactory<csgo::mod::AutoStrafer>::CreateModule() {
    return new csgo::mod::impl::AutoStrafer();
}
}
namespace aw::csgo::mod::impl {
AutoStrafer::AutoStrafer() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 2, CallbackFlags::Default, &AutoStrafer::OnPreMove);
}

void AutoStrafer::OnPreMove(LocalPreMove& move) {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscMovement->strafeEnabled->GetValue() ||
        !sdk::IsLocalPlayerAlive() || move.fields44[0]) return;
    auto* player = move.player;
    origin = player->vtable->getAbsOrigin(player);
    auto* collision = player->vtable->getCollideable(player);
    mins = collision->vtable->mins(collision);
    maxs = collision->vtable->maxs(collision);
    flags = player->Property<int>(sdk::BasePlayer::__prop_GetFlags);
    lastAngles = moveAngles;
    moveAngles = move.moveAngles;
    const float dt = sdk::GlobalVars::Client().interval_per_tick;
    acceleration = sdk::sv_airaccelerate->SilentGetFloat() * g_localMovement->GetMoveSpeed() * dt
                 * player->Property<float>(sdk::BasePlayer::m_surfaceFriction);
    velocity = player->Property<Vector3>(player->__offset_GetVelocity());
    speed = velocity.Length2D();
    velocityYaw = speed >= std::fmin(acceleration, 30.0f) ? velocity.YawAngle() : moveAngles.yaw;
    const float angle = std::asin(std::fmax(30.0f - acceleration, 15.0f) / speed);
    idealTurn = RadToDeg(std::isnan(angle) ? kPi * 0.5f : std::clamp(angle, 0.0f, kPi * 0.5f));
    CreateMove(move);
    move.moveAngles = moveAngles;
    g_localMovement->FixMovement(move);
}

bool AutoStrafer::IsHittingObstacleInFuture(float seconds, float turn) {
    float side = sdk::cl_sidespeed->SilentGetFloat();
    if (turn > 0) side = -side;
    EulerAngles angles{0, RadToDeg(std::atan2(velocity.y, velocity.x)), 0};
    ReplicatedMovement movement(origin, velocity, mins, maxs);
    while (seconds > 0) {
        angles.yaw = AngleNormalize(angles.yaw + turn);
        if (movement.PredictTick(0, side, angles, true)) return true;
        const float frameTime = sdk::GlobalVars::Client().frametime;
        if (frameTime <= 0) break;
        seconds -= frameTime;
    }
    return false;
}

void AutoStrafer::CircleStrafe(sdk::UserCmd* cmd) {
    const float seconds = std::clamp(320.0f / speed, 0.35f, 1.0f);
    const float start = std::fmin(idealTurn, 5.0f);
    float turn = start;
    while (turn <= 5.0f && IsHittingObstacleInFuture(seconds, turn)) turn += 0.2f;
    if (turn <= 5.0f) {
        turn += 0.4f;
    } else {
        turn = start;
        while (turn >= -2.25f && IsHittingObstacleInFuture(seconds, turn)) turn -= 0.2f;
        if (turn >= -2.25f) {
            turn -= 0.4f;
        } else {
            sdk::TraceFilterWorldOnly filter;
            Vector3 normal;
            float hits = 0;
            for (float angle = 0; angle < 2 * kPi; angle += kPi / 10) {
                const Vector3 end{origin.x + std::cos(angle) * 64, origin.y + std::sin(angle) * 64, origin.z};
                const auto trace = sdk::TraceHull(origin, end, mins, maxs, 0x20010009, &filter);
                if (trace.fraction < 1) {
                    normal.x += trace.plane.normal.x;
                    normal.y += trace.plane.normal.y;
                    normal.z += trace.plane.normal.z;
                    ++hits;
                }
            }
            if (hits && normal.z / hits < 0.1f) {
                const float wallYaw = RadToDeg(std::atan2(normal.y / hits, normal.x / hits));
                turn = AngleNormalize(circleYaw - wallYaw) * -0.1f;
            }
        }
    }
    circleYaw = AngleNormalize(circleYaw + turn);
    moveAngles.yaw = turn > 0 ? circleYaw - 90 : circleYaw + 90;
    cmd->forwardMove = sdk::cl_forwardspeed->SilentGetFloat();
    cmd->sideMove = 0;
}

void AutoStrafer::CreateMove(LocalPreMove& move) {
    auto* player = move.player;
    auto& cmd = *move.command;
    if (player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) != 2) return;
    const auto* settings = g_menuMiscMovement;
    if (settings->disableOnNade->GetValue()) {
        auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        if (entity && reinterpret_cast<sdk::WeaponCSBase*>(entity)->GetCSWpnData()->type == 9) return;
    }

    const bool grounded = (flags & 1) && !(cmd.buttons & 2);
    const int mode = settings->strafeMode->GetValue();
    if (g_input->IsButtonDownFiltered(settings->circleStrafe->GetValue()) && !grounded) {
        CircleStrafe(&cmd);
    } else {
        if (g_input->IsButtonDownFiltered(settings->snakeStrafe->GetValue()) && !grounded) {
            if ((snakeDirection == 1 && snakeOffset > 30) || (snakeDirection != 1 && snakeOffset < -30))
                snakeDirection = -snakeDirection;
            snakeOffset += snakeDirection * idealTurn;
            moveAngles.yaw += snakeDirection > 0 ? 90 - snakeOffset : snakeOffset - 90;
            cmd.forwardMove = sdk::cl_forwardspeed->SilentGetFloat();
            cmd.sideMove = 0;
        } else {
            snakeOffset = 0;
            const bool wasd = settings->wasdStrafe->GetValue();
            if (!grounded && settings->airStrafe->GetValue() && (cmd.sideMove == 0 || wasd)) {
                if (mode == 4) {
                    if (moveAngles.yaw != lastAngles.yaw) {
                        const float side = sdk::cl_sidespeed->SilentGetFloat();
                        cmd.sideMove = AngleDiff(moveAngles.yaw, lastAngles.yaw) < 0 ? side : -side;
                    }
                } else if (wasd || cmd.forwardMove >= 0) {
                    if (wasd && (cmd.forwardMove != 0 || cmd.sideMove != 0))
                        moveAngles.yaw += RadToDeg(std::atan2(-cmd.sideMove, cmd.forwardMove));
                    const float limit = settings->strafeLimit->GetValue() * idealTurn;
                    const float delta = std::clamp(AngleDiff(moveAngles.yaw, velocityYaw), -limit, limit);
                    const float yaw = velocityYaw + delta;
                    const float correction = idealTurn > std::fabs(delta) ? idealTurn - std::fabs(delta) * 0.5f : idealTurn;
                    moveAngles.yaw = delta > 0 ? yaw + 90 - correction : yaw + correction - 90;
                    cmd.forwardMove = sdk::cl_forwardspeed->SilentGetFloat();
                    cmd.sideMove = 0;
                }
            }
        }
        circleYaw = moveAngles.yaw;
    }

    if (mode == 2) {
        if (!grounded) {
            moveAngles.yaw -= 90;
            cmd.forwardMove = cmd.sideMove;
        }
        cmd.sideMove = 0;
    } else if (mode == 3) {
        if (!grounded && cmd.sideMove != 0) {
            cmd.forwardMove = sdk::cl_forwardspeed->SilentGetFloat();
            moveAngles.yaw += cmd.sideMove > 0 ? -90 : 90;
        }
        cmd.sideMove = 0;
    }
    if (mode >= 1 && mode <= 3) cmd.viewAngles = moveAngles;
    cmd.buttons &= ~0x618;
    if (mode) {
        if (cmd.sideMove != 0) cmd.buttons |= cmd.sideMove > 0 ? 0x400 : 0x200;
        if (cmd.forwardMove != 0) cmd.buttons |= cmd.forwardMove > 0 ? 8 : 16;
    }
}
}
