#include "rage_antiaim.hpp"
#include "cheatsecurity.hpp"
#include "common_ui.hpp"
#include "localweapon.hpp"
#include "rage_aimbot.hpp"
#include "serverstate.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/antiaimselect.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <cmath>

namespace aw::csgo::mod::impl {
void RageAntiAim::ApplyPitch(LocalPostMove& move) {
    auto& pitch = move.command->viewAngles.pitch;
    pitch = g_menuRageAntiAim->GetPitch(pitch);
}

void RageAntiAim::ApplyBackward(LocalPostMove& move, ui::AntiAimSelection* selection) {
    move.command->viewAngles.yaw += selection->angle;
}

void RageAntiAim::ApplySpinbot(LocalPostMove& move, ui::AntiAimSelection* selection) {
    const float step = sdk::GlobalVars::Client().interval_per_tick * 6.0000005f * selection->spinSpeed->GetValue();
    spinYaw = std::fmod(spinYaw + step, 360.0f);
    move.command->viewAngles.yaw = spinYaw + selection->angle;
}

void RageAntiAim::ApplyDesync(LocalPostMove& move, ui::AntiAimSelection* selection) {
    auto& angles = move.command->viewAngles;
    angles.yaw += selection->angle;
    if (g_cheatSecurity->IsValveViewDeltaLimit()) return;
    const float rotation = selection->rotation->GetValue();
    if (move.sendPacket) {
        const float roll = g_menuRageAntiAim->GetRoll();
        angles.roll = rotation > 0 ? -roll : roll;
    } else {
        angles.yaw += rotation * 2;
    }
}

void RageAntiAim::ApplyDesyncJitter(LocalPostMove& move, ui::AntiAimSelection* selection) {
    auto& angles = move.command->viewAngles;
    angles.yaw += selection->angle;
    if (g_cheatSecurity->IsValveViewDeltaLimit()) return;
    const float rotation = selection->rotation->GetValue();
    if (move.sendPacket) {
        angles.yaw += (180.0f - rotation * 2) * jitterSign + 180.0f;
        angles.roll = g_menuRageAntiAim->GetRoll() * jitterSign;
        jitterSign = -jitterSign;
    } else if (jitterSide && g_menuRageAntiAim->antiResolver->GetValue()) {
        angles.yaw += 180.0f;
    }
}

void RageAntiAim::ApplyAntiAim(LocalPostMove& move, ui::AntiAimSelection* selection) {
    g_serverState->ProcessCreateMoveRequests(move);
    switch (selection->style) {
    case ui::AntiAimStyle::Backward:
        ApplyPitch(move);
        ApplyBackward(move, selection);
        break;
    case ui::AntiAimStyle::Spinbot:
        ApplyPitch(move);
        ApplySpinbot(move, selection);
        break;
    case ui::AntiAimStyle::Desync:
        ApplyPitch(move);
        ApplyDesync(move, selection);
        break;
    case ui::AntiAimStyle::DesyncJitter:
        ApplyPitch(move);
        ApplyDesyncJitter(move, selection);
        break;
    default:
        break;
    }
}

void RageAntiAim::ApplyAngles(LocalPostMove& move) {
    if ((move.IsFiring() && !g_localWeapon->IsViewAnglesLocked()) || dropCommand == DropCommandState::WaitingForMove) return;
    if (g_cheatSecurity->IsValveViewDeltaLimit()) {
        if (g_ragebot->IsAiming()) return;
        auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(
            move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
        const auto* data = weapon ? weapon->GetCSWpnData() : nullptr;
        if (data && data->cycleTime < 1 && data->cycleTime * 1.25f > sdk::GlobalVars::Client().realtime - lastShotTime)
            return;
    }
    if (!g_cheatSecurity->IsValveViewDeltaLimit()) {
        TraceHideDirection trace(move.player, move.eyePosition);
        auto* aim = static_cast<RageAimbot*>(g_ragebot);
        float yaw;
        const auto direction = trace.CalcHideDirection(aim ? &aim->targeting : nullptr, &yaw);
        if (direction != HideDirection::None && ApplyFakeExpose(move, direction, yaw)) return;
    }
    auto& settings = *g_menuRageAntiAim;
    HideDirection direction = HideDirection::Forward;
    if ((settings.atTargets->GetValue() || settings.atEdges->GetValue()) && !AutoDirToWalls(move, direction))
        AutoDirToTargets(move);
    side = direction;
    auto* selection = settings.base.get();
    if (side == HideDirection::Left) selection = settings.left.get();
    else if (side == HideDirection::Right) selection = settings.right.get();
    ApplyAntiAim(move, selection);
}
}
