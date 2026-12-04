#include "legit_aimbot.hpp"
#include "common_modules.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-lua-x86/lib_callbacks.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod::impl {
namespace {
EulerAngles addAngles(const EulerAngles& a, const EulerAngles& b) {
    return {a.pitch + b.pitch, a.yaw + b.yaw, a.roll + b.roll};
}
EulerAngles subtractAngles(const EulerAngles& a, const EulerAngles& b) {
    return {a.pitch - b.pitch, a.yaw - b.yaw, a.roll - b.roll};
}
EulerAngles aimPunch(sdk::CSPlayer* player) {
    const auto& angles = player->Property<EulerAngles>(sdk::BasePlayer::__prop_GetAimPunchAngle);
    const float scale = sdk::weapon_recoil_scale->SilentGetFloat();
    return {angles.pitch * scale, angles.yaw * scale, angles.roll * scale};
}
}

void LegitAimbot::Triggerbot(sdk::UserCmd* command) {
    auto& page = *g_menuLegitTriggerbot;
    if (!g_input->IsButtonDownFiltered(page.triggerKey->GetValue()) && !page.autoFire->GetValue()) return;

    const auto group = page.weaponSettings->effectiveCategory;
    auto angles = move->inputAngles;
    if (page.antiRecoil[group]->GetValue()) angles = addAngles(angles, aimPunch(move->player));
    const float spread = page.hitChance[group]->GetValue() * 0.01f;
    const int tick = ScanPlayerHitboxes(move->eyePosition, angles.Forward(), spread, true);
    if (tick == -1) {
        triggerStartTime = elapsed;
        return;
    }
    command->tickCount = tick;
    triggerHit = true;
    if (elapsed > triggerStartTime + page.delay[group]->GetValue() * 0.001f) {
        command->buttons |= 1;
        constexpr double samplesPerSecond = 1.0 / static_cast<double>(0.01f);
        SimpleRandomBase<SimpleRandomBase32> random(static_cast<int>(elapsed * samplesPerSecond) ^ 0x40000000);
        burstUntil = elapsed + random.Float(0.05f, 0.15f) + page.burst[group]->GetValue() * 0.001f;
    }
}

void LegitAimbot::Aimbot(sdk::UserCmd* command) {
    const auto& page = *g_menuLegitWeapon;
    const auto accuracy = page.accuracy->effectiveCategory;
    const auto target = page.target->effectiveCategory;
    const int type = hitscanWeapon->GetCSWpnData()->type;
    const bool revolver = hitscanWeapon->GetItemDefinitionIndex() == 64;
    bool active = canAttack && (g_input->IsButtonDownFiltered(g_menuLegitAimbot->aimKey->GetValue()) ||
                                g_menuLegitAimbot->autoFire->GetValue() || aimUntil > elapsed);
    if ((type == 1 || type == 5) && !revolver && !primaryReady) active = false;

    auto* list = sdk::ClientEntityList::Get();
    EulerAngles wanted;
    if (!active) {
        targetIndex = -1;
        SimpleRandomBase<SimpleRandomBase32> random(static_cast<int>(elapsed));
        curveFactor = random.Float(-1.5f, 1.5f);
        aimStartTime = elapsed;
        firstShotDelay = page.firstShotDelay[target]->GetValue() * 0.001f;
    } else if (GetTargetDirection(wanted)) {
        auto* entity = list->vtable->getClientEntity(list, targetIndex);
        auto current = viewAngles;
        const int recoilMode = page.recoil[accuracy]->GetValue();
        if (recoilMode > 0) {
            const float vertical = scaledRecoil.pitch * (page.vertical[accuracy]->GetValue() * 0.01f);
            const float fullPitch = current.pitch + scaledRecoil.pitch;
            current.pitch = vertical <= fullPitch - wanted.pitch ? fullPitch : current.pitch + vertical;
            current.yaw += scaledRecoil.yaw;
        }
        const float yawDelta = AngleDiff(current.yaw, wanted.yaw);
        const float curve = page.curve[page.aiming->effectiveCategory]->GetValue();
        EulerAngles delta{curve * yawDelta * curveFactor + wanted.pitch - current.pitch,
                          wanted.yaw - current.yaw, wanted.roll - current.roll};
        delta.Normalize();
        const float recoilBand = std::fabs(recoilAngles.pitch) * 1.5f;
        if (recoilMode <= 0 && delta.pitch > -recoilBand && delta.pitch < recoilBand) delta.pitch = 0;
        const auto center = entity->GetWorldSpaceCenter();
        const Vector3 offset{center.x - eyePosition.x, center.y - eyePosition.y, center.z - eyePosition.z};
        const float threshold = page.minimumFov[target]->GetValue() * (1000.0f / offset.Length());
        const float distance = std::sqrt(delta.yaw * delta.yaw + delta.pitch * delta.pitch);
        if (distance > threshold) {
            CalcSmoothDelta(delta);
            command->viewAngles = addAngles(command->viewAngles, delta);
            SetViewAngles(command);
        }
        if (g_menuLegitSemirage->silentAimbot->GetValue()) {
            auto silent = subtractAngles(wanted, recoilAngles);
            if (silent.Diff<1>(viewAngles) < 2.0f) command->viewAngles = silent;
        }
        if (g_menuLegitSemirage->autoStop->GetValue()) g_localMovement->CounterStrafe(*move);
        const float interval = sdk::GlobalVars::Client().interval_per_tick;
        if (g_menuLegitAimbot->fireOnPress->GetValue()) {
            command->buttons |= 1;
            if (move->input->buttons & 1) aimUntil = elapsed + firstShotDelay + interval;
        }
        firstShotDelay -= interval;
        if (firstShotDelay <= 0 || distance <= threshold) firstShotDelay = 0;
        else if (!revolver) command->buttons &= ~1;
    }
    if (previousTarget != targetIndex) {
        previousTarget = targetIndex;
        sdk::BaseHandle handle;
        if (auto* entity = list->vtable->getClientEntity(list, targetIndex))
            handle = entity->vtable->getRefEHandle(entity);
        aw::lua::LibCallbacks::GetInstance()->Run("AimbotTarget", &handle);
    }
}

void LegitAimbot::CreateMove_Weapon(sdk::UserCmd* command) {
    if (burstUntil > elapsed) command->buttons |= 1;
    const float interval = sdk::GlobalVars::Client().interval_per_tick;
    tickRate = static_cast<int>(1.0f / interval);
    tickScale = interval * 64.0f;
    recoilAngles = scaledRecoil = aimPunch(move->player);
    const auto accuracy = g_menuLegitWeapon->accuracy->effectiveCategory;
    scaledRecoil.yaw *= g_menuLegitWeapon->horizontal[accuracy]->GetValue() * 0.01f;
    viewAngles = command->viewAngles;
    if (g_menuLegitAimbot->enabled->GetValue() && toggled) Aimbot(command);

    if (g_menuLegitWeapon->recoil[accuracy]->GetValue() == 2) {
        if ((command->buttons & 1) && targetIndex == -1 && shots > 1) {
            if (primaryReady) {
                pendingRecoil = addAngles(pendingRecoil, subtractAngles(scaledRecoil, previousRecoil));
                previousRecoil = scaledRecoil;
            }
            auto delta = pendingRecoil;
            CalcSmoothDelta(delta);
            command->viewAngles = subtractAngles(command->viewAngles, delta);
            pendingRecoil = subtractAngles(pendingRecoil, delta);
            SetViewAngles(command);
        } else {
            pendingRecoil.Clear();
            previousRecoil = scaledRecoil;
        }
    }
    triggerHit = false;
    if (g_menuLegitTriggerbot->enabled->GetValue()) Triggerbot(command);
    if (!(command->buttons & 1)) shots = 0;
    else if (primaryReady) ++shots;

    if (hitscanWeapon->GetCSWpnData()->type == 1) {
        const float delay = g_menuLegitAimbot->pistolInterval->GetValue() * 0.001f;
        if (delay != 0 && hitscanWeapon->GetItemDefinitionIndex() != 64 &&
            (command->buttons & 1) && elapsed > nextPistolRelease && shots > 0) {
            command->buttons &= ~1;
            nextPistolRelease = elapsed + std::max(delay, interval + interval);
        }
    }
    if (GetBacktrackingTime() > 0 && !triggerHit && move->IsFiring()) {
        const auto angles = addAngles(move->inputAngles, aimPunch(move->player));
        const int tick = ScanPlayerHitboxes(move->eyePosition, angles.Forward(), 0, false);
        if (tick != -1) command->tickCount = tick;
    }
}
}
