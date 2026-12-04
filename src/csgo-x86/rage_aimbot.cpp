#include "rage_aimbot.hpp"
#include "cheatsecurity.hpp"
#include "common_modules.hpp"
#include "localweapon.hpp"
#include "predictionstate.hpp"
#include "replicated_record.hpp"
#include "shotlog.hpp"
#include "traceknifeattack.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-lua-x86/lib_callbacks.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/radio.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/vis_chams_builder.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <cmath>

namespace aw {
template<> csgo::mod::RageAimbot* ModuleWithFactory<csgo::mod::RageAimbot>::CreateModule() {
    return new csgo::mod::impl::RageAimbot();
}
}

namespace aw::csgo::mod::impl {
namespace {
sdk::WeaponCSBase* activeWeapon(sdk::CSPlayer* player) {
    return reinterpret_cast<sdk::WeaponCSBase*>(
        player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
}

void updateWeaponSettings(sdk::CSPlayer* player) {
    if (auto* weapon = activeWeapon(player)) {
        const auto type = ui::WeaponGroupbox::FromCSWeapon(weapon);
        g_menuRageAccuracy->UpdateWeapon(type);
        g_menuRageHitscan->UpdateWeapon(type);
    }
}

void setAimAngles(sdk::UserCmd& command, EulerAngles angles, bool silent) {
    command.viewAngles = angles;
    if (silent) return;
    angles.Validate();
    angles.Normalize();
    angles.Clamp();
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->setViewAngles(engine, angles);
}
}

RageAimbot::RageAimbot() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto listen = [&](int priority, auto callback) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, callback);
    };
    listen(0, &RageAimbot::OnPreMove);
    listen(0, &RageAimbot::OnPostMove);
    listen(10, &RageAimbot::OnLateMove);
    listen(1, &RageAimbot::OnFinishMove);
    listen(2, &RageAimbot::OnServerStateRequest);
    listen(0, &RageAimbot::OnEnemyAttackRequest);
    listen(0, &RageAimbot::OnRender);
}

void RageAimbot::OnEnemyAttackRequest(EnemyAttackCheckRequest& event) {
    if (IsActive(nullptr)) event.requested = true;
}

void RageAimbot::OnServerStateRequest(ServerStateEarlyRequest& event) {
    if (!sdk::IsLocalPlayerAlive()) return;
    burstInterval -= sdk::GlobalVars::Client().interval_per_tick;
    if (burstInterval < 0.0f) {
        burstInterval = 0.0f;
        burstCount = 0;
    }

    doubleFire = defensiveFire = hideShots = false;
    int mode = 0;
    if (IsActive(&event.move) && !g_antiaim->IsFakeDucking()) {
        auto& page = *g_menuRageAccuracy;
        mode = page.fireMode[page.attack->effectiveCategory]->GetValue();
        doubleFire = mode == 3;
        defensiveFire = mode >= 2 && !g_predictionState->GetPotentialEnemyAttacks().empty();
        hideShots = mode == 1;
    }

    auto* requests = g_serverState->GetRequestData();
    if (hitChance.fireModeActive)
        requests->burst.Min(g_serverState->GetTicksAllowedForProcessing());
    hitChance.fireModeActive = mode > 0;
    if (!hitChance.fireModeActive || g_serverState->GetCommandsBurstedThisMove() == 0)
        requests->shift.Reset();
    else
        requests->shift.Min(g_serverState->GetTicksAllowedForProcessing());

    if (!hitChance.fireModeActive) return;
    requests->choke.Max(1);
    if (burstInterval <= 0.1f && g_predictionState->GetPotentialEnemyAttacks().empty() &&
        indicatorTicks < g_serverState->GetMaxUserCmdProcessTicks() - 4) {
        requests->choke.Reset();
        requests->choke.Min(g_serverState->GetMaxUserCmdProcessTicks());
    }

    const double realTime = GetRealTime();
    if (!g_predictionState->GetPotentialEnemyAttacks().empty())
        fireModeRequestTime = realTime + 2.0;
    if (realTime > fireModeRequestTime && IsAllowedFireMode()) {
        requests->shift.Min(1000);
        fireModeRequestTime = realTime + 5.0;
    }
}

void RageAimbot::ApplyFireModeRequest(LocalMoveBase& move, bool predicting) {
    if (!IsAllowedFireMode()) return;
    auto* requests = g_serverState->GetRequestData();
    if (doubleFire) {
        if (indicatorTicks >= g_serverState->GetMaxUserCmdProcessTicks() - 4 &&
            burstInterval <= 0.0f) {
            requests->shift.Reset();
            requests->burst.Min(indicatorTicks);
            if (!predicting) burstInterval = 0.4f;
        }
    } else if (hideShots) {
        if (indicatorTicks >= 4) {
            requests->shift.Min(std::min(indicatorTicks, 5));
            requests->burst.Reset();
        }
    } else if (!defensiveFire) {
        requests->shift.Reset();
        requests->burst.Reset();
    }

    if (!g_antiaim->IsFakeDucking() && !requests->choke.IsSet())
        requests->choke.Max(0);
}

bool RageAimbot::IsAllowedFireMode() {
    auto* player = sdk::GetLocalPlayer();
    if (!player) return false;
    auto* weapon = activeWeapon(player);
    if (!weapon || weapon->GetItemDefinitionIndex() == 64) return false;
    const int type = weapon->GetCSWpnData()->type;
    return (type >= 0 && type <= 6) || type == 8;
}

void RageAimbot::OnLateMove(LocalPostMove& move) {
    if (!sdk::IsLocalPlayerAlive() || !IsActive(&move)) return;
    viewDeltaLimited = g_cheatSecurity->IsValveViewDeltaLimit();
    if (!viewDeltaLimited) return;
    maxViewDelta = 59.0f;
    auto& angles = move.command->viewAngles;
    const auto requested = angles;
    auto limit = [&](float wanted, float previous) {
        return previous + std::fmax(std::fmin(AngleDiff(wanted, previous), maxViewDelta), -maxViewDelta);
    };
    angles = {limit(requested.pitch, lastCommandAngles.pitch), limit(requested.yaw, lastCommandAngles.yaw),
              lastCommandAngles.roll};
    angles.Normalize();
    const float pitch = AngleDiff(requested.pitch, angles.pitch);
    const float yaw = AngleDiff(requested.yaw, angles.yaw);
    if (yaw * yaw + pitch * pitch > 2.0f) move.command->buttons &= ~1;
    lastCommandAngles = angles;
}

void RageAimbot::OnPreMove(LocalPreMove& move) {
    if (!sdk::IsLocalPlayerAlive() || !IsActive(&move)) return;
    updateWeaponSettings(move.player);
    auto& options = *g_menuRageAccuracy;
    if (!(move.input->buttons & 2) && g_localMovement->IsWalking(move.player)) {
        if (move.IsInputMoving()) {
            if (g_input->IsButtonDown(options.slowKey->GetValue())) {
                const float scale = options.slowSpeed->GetValue() * 0.01f;
                g_localMovement->ScaleStrafe(move, g_localMovement->GetMoveSpeed() * scale);
            }
        } else if (options.quickStop->GetValue()) {
            g_localMovement->CounterStrafe(move);
        }
    }
    if (options.peekEnabled->GetValue()) PerformAutoPeek(move);
    else {
        peekActive = peekKeyDown = returning = false;
        peekState = 0;
    }
}

void RageAimbot::OnPostMove(LocalPostMove& move) {
    selectedTarget = {};
    hasTarget = aiming = logShot = probing = false;
    scopeRequested = stopRequested = false;
    updateWeaponSettings(move.player);
    fireTickBase = fireServerTick = -1;
    if (!sdk::IsLocalPlayerAlive()) return;
    if (IsActive(&move)) {
        PredictFireServerState(move);
        fireTickBase = g_replicatedState->GetTickBase();
        fireServerTick = g_replicatedState->GetServerTick();
        auto* weapon = activeWeapon(move.player);
        TraceKnifeAttack knife{};
        if (knife.Init(&targeting, move)) {
            if (g_menuRageAimbot->knife->GetValue()) ProcessAimKnife(move, knife);
        } else if (weapon->IsHitscan()) {
            PreAimHitscan(move, weapon);
            const int mode = g_menuRageAimbot->enabled->GetValue();
            if (mode == 1 || (mode == 2 && (move.command->buttons & 1))) hasTarget = ProcessAimHitscan(move, weapon);
            PostAimHitscan(move, weapon);
        }
        if (move.IsFiring()) OnWeaponFire(move, weapon);
    }
    RunLuaCallbacks();
}

void RageAimbot::OnWeaponFire(LocalPostMove& move, sdk::WeaponCSBase* weapon) {
    if (g_menuRageAccuracy->peekEnabled->GetValue() && peekActive) returning = true;
    if (g_menuRageAimbot->antiRecoil->GetValue() && weapon->IsHitscan()) {
        const auto& punch = move.player->Property<EulerAngles>(sdk::BasePlayer::__prop_GetAimPunchAngle);
        const float scale = sdk::weapon_recoil_scale->SilentGetFloat();
        auto& view = move.command->viewAngles;
        view.pitch -= punch.pitch * scale;
        view.yaw -= punch.yaw * scale;
        view.roll -= punch.roll * scale;
    }

    ApplyFireModeRequest(move, false);
    g_serverState->ProcessCreateMoveRequests(move);
    if (logShot) {
        if (burstInterval > 0.0f) ++burstCount;
        AdjustShotTimeRequests();
        g_serverState->ProcessCreateMoveRequests(move);
    }
    g_predictionState->UpdateTickTime(move);
    g_localWeapon->UpdateWeaponFireVars(move, g_serverState->GetTimeBase(), true);
}

void RageAimbot::AdjustShotTimeRequests() {
    if (!selectedTarget.replica || !selectedTarget.record) return;
    float targetStart = 0, targetEnd = 0;
    selectedTarget.replica->history.CalcTargetTimeRange(targetStart, targetEnd);
    const float desiredTime = selectedTarget.replica->simulationTime;
    const float tickInterval = sdk::GlobalVars::Client().interval_per_tick;
    auto* requests = g_serverState->GetRequestData();

    if (desiredTime > targetEnd) {
        const int ticks = static_cast<int>((desiredTime - targetEnd) / tickInterval + 0.5f);
        if (requests->burst.GetMin() > ticks)
            requests->burst.Max(requests->burst.GetMin() - ticks);
        if (requests->shift.GetMin() > ticks)
            requests->shift.Max(requests->shift.GetMin() - ticks);
        return;
    }
    if (targetStart <= desiredTime) return;

    const int ticks = static_cast<int>((targetStart - desiredTime) / tickInterval + 0.5f);
    const int burstMin = requests->burst.GetMin();
    const int shiftMin = requests->shift.GetMin();
    if (burstMin <= shiftMin) {
        const int target = burstMin + ticks;
        if (target <= indicatorTicks) requests->burst.Min(target);
    } else {
        const int target = shiftMin + ticks;
        if (target <= indicatorTicks) requests->shift.Min(target);
    }
}

bool RageAimbot::ProcessAimKnife(LocalPostMove& move, TraceKnifeAttack& knife) {
    if (!move.canAttack || !move.primaryReady) return false;
    auto* entities = sdk::ClientEntityList::Get();
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        auto* player = static_cast<sdk::CSPlayer*>(entities->vtable->getClientEntity(entities, i));
        if (!targeting.IsValidTarget(player, true)) continue;
        auto* enemy = g_replicatedState->GetEnemyPlayer(player);
        if (!enemy) continue;
        ReplicatedRecord* records[] = {enemy->history.NewestValid(),
            g_menuRageAimbot->backtrack->GetValue() ? enemy->history.OldestValid() : nullptr};
        for (auto* record : records) {
            if (!record) continue;
            EulerAngles angles;
            auto mode = static_cast<ui::RageKnifebotMode>(g_menuRageAimbot->knife->GetValue());
            const auto hit = knife.SwingPlayer(angles, player, mode, record);
            if (hit == TraceKnifeResult::Miss) continue;
            setAimAngles(*move.command, angles, g_menuRageAimbot->silentAim->GetValue());
            move.command->tickCount = g_replicatedState->GetTickCountForSimulationTime(record->simulationTime);
            auto& buttons = move.command->buttons;
            if (hit == TraceKnifeResult::Primary) buttons = (buttons | 1) & ~0x800;
            if (hit == TraceKnifeResult::Secondary) buttons = (buttons | 0x800) & ~1;
            g_serverState->GetRequestData()->choke.Max(0);
            return true;
        }
    }
    return false;
}

void RageAimbot::PredictFireServerState(LocalPostMove& move) {
    auto& requests = *g_serverState->GetRequestData();
    const auto saved = requests;
    requests.choke.Reset();
    g_serverState->PredictChokedCommands(move);
    const int available = g_serverState->GetTicksAllowedForProcessing();
    indicatorTicks = std::min(available, g_serverState->GetMaxUserCmdProcessTicks());
    ApplyFireModeRequest(move, true);
    g_serverState->PredictChokedCommands(move);
    g_predictionState->UpdateTickTime(move);
    g_localWeapon->UpdateWeaponFireVars(move, g_serverState->GetTimeBase(), true);
    requests = saved;
    g_serverState->PredictChokedCommands(move);
}

bool RageAimbot::ProcessAimHitscan(LocalPostMove& move, sdk::WeaponCSBase*) {
    const auto result = TraceTargets(move);
    if (result == RageTargetResult::Hit) {
        if (move.canAttack || move.fired) {
            const auto& point = selectedTarget.point;
            Vector3 delta{point.x - move.eyePosition.x, point.y - move.eyePosition.y, point.z - move.eyePosition.z};
            setAimAngles(*move.command, delta.Angles(), g_menuRageAimbot->silentAim->GetValue());
            move.command->tickCount = g_replicatedState->GetTickCountForSimulationTime(selectedTarget.record->simulationTime);
            aiming = true;
            move.command->buttons |= 1;
            if (move.primaryReady || move.fired) logShot = true;
        }
        return true;
    }
    auto& accuracy = *g_menuRageAccuracy;
    const auto group = accuracy.automate->effectiveCategory;
    if (result == RageTargetResult::InsufficientAccuracy) {
        if (doubleFire && accuracy.warp[group]->GetValue()) ApplyFireModeRequest(move, false);
    } else {
        if (!move.player->IsOnGround() || !accuracy.early[group]->GetValue()) return false;
        sdk::UserCmd command(*move.command);
        LocalPostMove future(move);
        future.command = &command;
        g_predictionState->BackupToPostMove(move);
        command.buttons &= ~1;
        auto* entity = future.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        auto* active = reinterpret_cast<sdk::WeaponCSBase*>(entity);
        const bool useScope = entity && entity->IsA<sdk::WeaponCSBaseGun>(true) &&
                              active->GetCSWpnData()->type == 5 && accuracy.IsAutoScope();
        for (int i = 0; i < 16; ++i) {
            if (useScope) {
                if (entity->Property<int>(sdk::WeaponCSBaseGun::__prop_GetZoomLevel)) command.buttons &= ~0x800;
                else command.buttons |= 0x800;
            }
            if (active && active->IsMostAccurate(useScope)) break;
            if (!g_localMovement->CounterStrafe(future)) break;
            g_localMovement->FixMovement(future);
            g_predictionState->PredictPlayerTick(future, false);
        }
        const auto& origin = future.player->vtable->getAbsOrigin(future.player);
        const auto eyeOffset = future.player->ReplicateViewOffset();
        future.eyePosition = {origin.x + eyeOffset.x, origin.y + eyeOffset.y, origin.z + eyeOffset.z};
        probing = true;
        const auto predicted = TraceTargets(future);
        probing = false;
        g_predictionState->RestoreToPostMove(move);
        if (predicted > RageTargetResult::InsufficientAccuracy) return false;
    }
    scopeRequested = accuracy.IsAutoScope();
    stopRequested = accuracy.stop[group]->GetValue() || accuracy.duck[group]->GetValue();
    return false;
}

void RageAimbot::RunLuaCallbacks() {
    sdk::BaseHandle handle;
    if (hasTarget) handle = selectedTarget.player->vtable->getRefEHandle(selectedTarget.player);
    if (handle != luaTarget) {
        luaTarget = handle;
        aw::lua::LibCallbacks::GetInstance()->Run("AimbotTarget", &handle);
    }
}

void RageAimbot::OnFinishMove(LocalFinishMove&) {
    if (!logShot) return;
    const auto& target = selectedTarget;
    auto* record = target.record;
    if (g_menuVisualsChams->onShot->IsEnabled() || g_commonLua->GetDrawModelCallbacks(false, false, false, true)) {
        if (record->flags & 2) g_replicatedState->LogShotMatrix(target.player, record->matrices[3].data());
    }
    auto* log = g_shotAnalysis->GetLastShot(false);
    if (!log) return;
    log->targetIndex = target.player->networkable.vtable->entityIndex(&target.player->networkable);
    log->simulationTime = record->simulationTime;
    log->hitbox = target.hitbox;
    log->hitChance = target.hitChance;
    log->predictedDamage = static_cast<int>(target.damage);
    log->predictedGroup = target.hitGroup;
    log->safePoint = target.overlap;
    if (auto* newest = target.replica->history.Newest())
        log->recordTimeDelta = newest->simulationTime - record->simulationTime;
    target.replica->OnShotFire(log);
}

void RageAimbot::PerformAutoPeek(LocalPreMove& move) {
    auto& settings = *g_menuRageAccuracy;
    const int mode = settings.peekType->GetValue();
    auto start = [&] {
        peekActive = true;
        peekStartTime = sdk::GlobalVars::Client().realtime;
        peekState = 1;
        FindAutoPeekDestination(move.player, peekOrigin);
    };
    auto stop = [&] {
        peekActive = false;
        peekState = 0;
        returning = false;
    };
    if (mode == 0 || mode == 1) {
        const bool down = g_input->IsButtonDownFiltered(settings.peekKey->GetValue());
        if (mode == 0) {
            if (!down) stop();
            else if (!peekState) start();
        } else {
            if (down && !peekKeyDown) {
                if (peekState) stop();
                else start();
            }
            peekKeyDown = down;
        }
    }
    if (!peekActive) return;
    if (peekState != 1 || !returning) {
        returning = false;
        return;
    }
    const auto& origin = move.player->vtable->getAbsOrigin(move.player);
    const Vector3 delta{peekOrigin.x - origin.x, peekOrigin.y - origin.y, peekOrigin.z - origin.z};
    if (delta.LengthSqr() >= 16.0f) {
        move.moveAngles.yaw = delta.YawAngle();
        move.command->forwardMove = sdk::cl_forwardspeed->SilentGetFloat();
        move.command->sideMove = 0;
        g_localMovement->FixMovement(move);
    } else {
        if (mode == 0 && !settings.peekOrigin->GetValue()) peekState = 2;
        returning = false;
    }
}

void RageAimbot::PostAimHitscan(LocalPostMove& move, sdk::WeaponCSBase* weapon) {
    auto& page = *g_menuRageAccuracy;
    const auto group = page.automate->effectiveCategory;
    const auto enabled = [group](const auto& controls) {
        const auto& control = controls[group];
        return control && control->GetValue();
    };
    auto* entity = move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    auto* active = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    auto& buttons = move.command->buttons;
    if (active) {
        const auto* data = active->GetCSWpnData();
        if ((enabled(page.pistol) || hasTarget) && !data->fullAuto &&
            (!move.primaryReady || move.player->Property<int>(sdk::CSPlayer::__prop_GetShotsFired) > 0))
            buttons &= ~1;
        if (enabled(page.revolver) && active->GetItemDefinitionIndex() == 64 && move.canAttack) {
            if (!move.primaryReady) buttons |= 1;
            else if (!(buttons & 1)) buttons |= 0x800;
        }
        if (data->fullAuto && active->IsHitscan() && active->GetItemDefinitionIndex() != 64 && !move.primaryReady)
            buttons &= ~1;
    }
    const float now = sdk::GlobalVars::Client().curtime;
    if (stopRequested && !enabled(page.betweenShots) && weapon->GetCSWpnData()->cycleTime > 0.5f &&
        move.nextAttackTime - now > 0.5f)
        stopRequested = false;
    if (stopRequested) {
        if (!returning) g_localMovement->AutoStopNextTick(enabled(page.stop), enabled(page.duck));
        if (!move.primaryReady) g_localMovement->ApplyAutoStop(move);
    }
    if (!entity || !entity->IsA<sdk::WeaponCSBaseGun>(true) || active->GetCSWpnData()->type != 5 ||
        now < move.player->Property<float>(sdk::BaseCombatCharacter::__prop_GetNextAttack)) return;
    const bool scoped = entity->Property<int>(sdk::WeaponCSBaseGun::__prop_GetZoomLevel) != 0;
    const bool wantsScope = hasTarget || scopeRequested;
    if ((wantsScope && !scoped && enabled(page.scope)) || (!wantsScope && scoped && enabled(page.unscope)))
        buttons = (buttons & ~1) | 0x800;
}
}
