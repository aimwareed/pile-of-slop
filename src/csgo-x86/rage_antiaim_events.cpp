#include "rage_antiaim.hpp"
#include "cheatsecurity.hpp"
#include "clientservernetinfo.hpp"
#include "common_ui.hpp"
#include "rage_aimbot.hpp"
#include "serverstate.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/convar.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstring>
#include <new>

namespace aw {
template<> csgo::mod::RageAntiAim* ModuleWithFactory<csgo::mod::RageAntiAim>::CreateModule() {
    return new (std::nothrow) csgo::mod::impl::RageAntiAim();
}
}

namespace aw::csgo::mod::impl {
RageAntiAim::RageAntiAim() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto listen = [&](int priority, auto callback) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, callback);
    };
    listen(1, &RageAntiAim::OnPreMove);
    listen(1, &RageAntiAim::OnPostMove);
    listen(INT_MAX - 100, &RageAntiAim::OnLateMove);
    listen(0, &RageAntiAim::OnServerStateRequest);
    listen(0, &RageAntiAim::OnGameEvent);
    listen(INT_MIN, &RageAntiAim::OnSendNetMsg);
    listen(-10, &RageAntiAim::OnRender);
}

void RageAntiAim::OnPreMove(LocalPreMove& move) {
    duckAmount = move.player->Property<float>(sdk::BasePlayer::__prop_GetDuckAmount);
    exposeFraction = -1;
    exposeActive = false;
    if (!CheckCondition(move.player, move.input->buttons, false)) {
        fakeDucking = false;
        return;
    }
    ApplyFakeDuck(move);
    if (!CheckCondition(move.player, move.input->buttons, true)) return;
    pendingForwardMove = 0;
    if (g_cheatSecurity->IsValveViewDeltaLimit()) return;
    const bool desync = IsDesyncEnabled() && !static_cast<RageAimbot*>(g_ragebot)->IsAutoPeekReturning();
    if (!microMovementNextTick && !desync) return;
    microMovementNextTick = false;
    if (move.IsInputMoving()) return;
    const auto& velocity = move.player->Property<Vector3>(move.player->__offset_GetAbsVelocity());
    if (!(velocity.LengthSqr2D() < 8) || !move.player->IsOnGround()) return;
    constexpr float step = 1.0009765625f;
    pendingForwardMove = -step;
    if (microMovementPhase > 1) {
        pendingForwardMove = step;
        microMovementPhase = 0;
    }
    ++microMovementPhase;
    move.command->forwardMove = pendingForwardMove;
}

void RageAntiAim::OnPostMove(LocalPostMove& move) {
    if (move.IsFiring()) {
        lastShotTime = sdk::GlobalVars::Client().realtime;
        lastShotEye = move.eyePosition;
    }
    if (CheckCondition(move.player, move.input->buttons, true)) ApplyAngles(move);
}

void RageAntiAim::OnLateMove(LocalPostMove& move) {
    if (pendingForwardMove == 0) return;
    move.command->forwardMove = pendingForwardMove;
    move.command->sideMove = 0;
    if (move.command->buttons & 4) move.command->forwardMove *= 3.030303f;
    pendingForwardMove = 0;
}

void RageAntiAim::OnSendNetMsg(hk::SendNetMsg& event) {
    constexpr int stringCommand = 5, move = 9;
    if (event.message->vtable->getType(event.message) == move && dropCommand == DropCommandState::WaitingForMove) {
        dropCommand = DropCommandState::Reissuing;
        auto* engine = sdk::EngineClient::Get();
        engine->vtable->clientCmdUnrestricted(engine, "drop", false);
    }

    auto* message = event.message;
    if (message->vtable->getType(message) != stringCommand) return;
    if (dropCommand == DropCommandState::Reissuing) {
        dropCommand = DropCommandState::Idle;
    } else if (dropCommand == DropCommandState::Idle) {
        const auto* command = static_cast<sdk::StringNetMessage*>(message)->payload;
        if (std::strcmp(command->View().data(), "drop") == 0) {
            dropCommand = DropCommandState::WaitingForMove;
            event.send = false;
        }
    }
}

void RageAntiAim::ApplyFakeDuck(LocalPreMove& move) {
    if ((g_cheatSecurity->IsValveDS() && g_cheatSecurity->IsAntiUntrusted()) ||
        g_cheatSecurity->IsAntiSMAC()) {
        fakeDucking = false;
        return;
    }
    if (!field28) {
        field28 = true;
        field36 = 0;
    }

    auto& command = *move.command;
    command.buttons |= 0x400000;
    if (!IsFakeDucking(move.player, command.buttons)) {
        fakeDucking = false;
        return;
    }

    fakeDucking = true;
    const int maxTicks = g_serverState->GetMaxUserCmdProcessTicks() - 1;
    const float duckSpeed = move.player->Property<float>(sdk::BasePlayer::__prop_GetDuckSpeed);
    const float tickInterval = sdk::GlobalVars::Client().interval_per_tick;
    float fullDuckTime = std::fmax(duckSpeed, 1.5f) * tickInterval;
    float duckStep = duckSpeed * 0.8f * tickInterval;
    if (move.player->Property<bool>(sdk::CSPlayer::__prop_IsDefusing)) {
        fullDuckTime *= 0.4f;
        duckStep *= 0.4f;
    }

    const int choked = sdk::GetClientState()->CommandField(sdk::BaseClientState::chokedcommands);
    command.buttons &= ~4;
    const int ticksToDuck = static_cast<int>((1.0f - duckAmount) / duckStep + 0.5f);
    bool shouldDuck = field28;
    if (field28) {
        command.buttons |= 4;
    } else if (choked + ticksToDuck + 1 >= maxTicks) {
        field28 = true;
        shouldDuck = true;
    }

    field36 = maxTicks;
    if (static_cast<int>(duckAmount / fullDuckTime + 0.5f) == 0) field28 = true;
    if (shouldDuck && ticksToDuck <= 3) {
        field28 = false;
        field36 = 0;
    }

    g_serverState->GetRequestData()->choke.Min(field36);
    g_serverState->ProcessCreateMoveRequests(move);
}

bool RageAntiAim::ApplyFakeExpose(LocalPostMove& move, HideDirection direction, float yaw) {
    if (!exposeToggled || direction == HideDirection::None || direction == HideDirection::Forward)
        return false;
    if (move.player->Property<Vector3>(move.player->__offset_GetAbsVelocity()).LengthSqr() > 64.0f)
        return false;

    exposeActive = true;
    auto* requests = g_serverState->GetRequestData();
    const int targetTick = g_serverState->GetTickBase() + 1;
    const auto& globals = sdk::GlobalVars::Client();
    const int mode = g_menuRageAntiAim->exposeType->GetValue();
    int action = 2;

    if (mode == 0) {
        const int ticksPerUpdate = static_cast<int>(1.0f / globals.interval_per_tick) - 1;
        const int position = targetTick % static_cast<int>(1.0f / globals.interval_per_tick);
        if (position == ticksPerUpdate) {
            action = 1;
            exposeTicks = 0;
        }
        requests->choke.Max(0);
        if (exposeTicks > 0 && (exposeTicks & 1) == 0) move.restorePreMove = true;
        ++exposeTicks;
        requests->shift.Min(16);
        exposeFraction = static_cast<float>(position) /
            static_cast<float>(static_cast<int>(1.0f / globals.interval_per_tick));
    } else if (mode == 1) {
        const int localTick = globals.tickcount -
            move.player->Property<int>(sdk::BasePlayer::__prop_GetTickBase) %
            globals.timestampNetworkingBase;
        const int updateInterval = localTick % globals.timestampRandomizeWindow;
        const int startTick = localTick - updateInterval;
        const int elapsed = targetTick >= startTick ? targetTick - startTick : 0;
        requests->choke.Max(0);
        requests->shift.Min(5);
        exposeFraction = static_cast<float>(elapsed) /
            static_cast<float>(globals.timestampRandomizeWindow - 1);
        action = elapsed != 0 ? 2 : 1;
    } else {
        return false;
    }

    exposeFraction = std::clamp(exposeFraction, 0.0f, 1.0f);
    ApplyPitch(move);
    auto& viewYaw = move.command->viewAngles.yaw;
    if (action == 1) {
        if (direction == HideDirection::Left)
            viewYaw = yaw - 90.0f;
        else
            viewYaw = yaw + 90.0f;
        move.suppressAnimationUpdate = true;
        return true;
    }

    if (direction == HideDirection::Left)
        viewYaw = yaw + 90.0f;
    else
        viewYaw = yaw - 90.0f;
    return true;
}

void RageAntiAim::OnServerStateRequest(ServerStateEarlyRequest& event) {
    if (!CheckCondition(event.move.player, event.move.command->buttons, true)) return;
    auto* requests = g_serverState->GetRequestData();
    if (exposeActive) {
        requests->choke.Reset();
    } else if (fakeDucking) {
        if (field36 <= 0) requests->choke.Reset();
        else requests->choke.Min(field36);
    } else if (IsDesyncEnabled()) {
        if (g_serverState->GetCommandsBurstedThisMove() == 0) field20 = field20 == 0;
        requests->choke.Min(field20);
    }
}

void RageAntiAim::OnEnemyHit() {
    if (!g_menuRageAntiAim->antiResolver->GetValue()) jitterSide = false;
    else if (sdk::GetLocalPlayer()) SwitchAntiAimSide(static_cast<SwitchAntiAim>(2));
}

void RageAntiAim::OnEnemyAttack(const Vector3& start, const Vector3& impact) {
    if (!g_menuRageAntiAim->antiResolver->GetValue()) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) return;
    const auto origin = player->vtable->getAbsOrigin(player);
    const auto& velocity = player->Property<Vector3>(player->__offset_GetAbsVelocity());
    const float delay = 2 * g_networkInfo->GetLatencyTime(LatencyType::Measured);
    Vector3 toStart{start.x - (origin.x - velocity.x * delay), start.y - (origin.y - velocity.y * delay), 0};
    Vector3 shot{start.x - impact.x, start.y - impact.y, 0};
    SwitchAntiAimSide(static_cast<SwitchAntiAim>(toStart.Cross(shot).z < 0 ? 0 : 1));
}

void RageAntiAim::OnGameEvent(hk::GameEvent& event) {
    auto playerIndex = [&](const char* key) {
        auto* engine = sdk::EngineClient::Get();
        return engine->vtable->getPlayerForUserID(engine, event.event->GetInt(key, 0));
    };
    if (event.nameHash == 1704416297u) { // player_hurt
        const int victim = playerIndex("userid");
        const int attacker = playerIndex("attacker");
        event.event->GetInt("hitgroup", 0);
        auto* local = sdk::GetLocalPlayer();
        if (local && local->networkable.vtable->entityIndex(&local->networkable) == victim) {
            auto* list = sdk::ClientEntityList::Get();
            if (list->vtable->getClientEntity(list, attacker)) OnEnemyHit();
        }
    }
    if (event.nameHash != 3533675529u) return; // bullet_impact
    const int index = playerIndex("userid");
    auto* list = sdk::ClientEntityList::Get();
    auto* entity = list->vtable->getClientEntity(list, index);
    if (!entity || entity->networkable.vtable->isDormant(&entity->networkable) || !entity->IsA<sdk::CSPlayer>(true))
        return;
    auto* shooter = static_cast<sdk::CSPlayer*>(entity);
    Vector3 start = lastShotEye;
    if (shooter != sdk::GetLocalPlayer()) {
        const auto eyes = shooter->ReplicateViewOffset();
        const auto& origin = shooter->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
        start = {origin.x + eyes.x, origin.y + eyes.y, origin.z + eyes.z};
    }
    const Vector3 impact{event.event->GetFloat("x", 0), event.event->GetFloat("y", 0), event.event->GetFloat("z", 0)};
    auto* local = sdk::GetLocalPlayer();
    if (local && shooter->IsEnemyTo(local) && local != shooter && DistanceToRay(local->GetWorldSpaceCenter(), start, impact) < 60)
        OnEnemyAttack(start, impact);
}
}
