#include "predictionstate.hpp"
#include "localweapon.hpp"
#include "replicated_record.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../csgo-hk-x86/prediction_events.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/prediction.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <climits>
#include <cstdlib>
#include <limits>

namespace aw {
template<> csgo::mod::PredictionState* ModuleWithFactory<csgo::mod::PredictionState>::CreateModule() {
    return new csgo::mod::impl::PredictionState();
}
}

namespace aw::csgo::mod::impl {
namespace {
void callEntityMethod(sdk::BaseEntity* entity, unsigned int slot) {
    using Method = void (__thiscall *)(sdk::BaseEntity*);
    reinterpret_cast<const Method*>(entity->vtable)[slot](entity);
}
sdk::BaseCombatWeapon* activeWeapon(sdk::BasePlayer* player) {
    return reinterpret_cast<sdk::BaseCombatWeapon*>(
        player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
}
}

PredictionState::PredictionState() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    const auto flags = CallbackFlags::Default;
    system->RegisterCallback(this, 0, flags, &PredictionState::OnLevelInit);
    system->RegisterCallback(this, 0, flags, &PredictionState::OnConnectionStart);
    system->RegisterCallback(this, INT_MIN + 1, flags, &PredictionState::OnPreMove);
    system->RegisterCallback(this, INT_MIN, flags, &PredictionState::OnPostMove);
    system->RegisterCallback(this, 1000, flags, &PredictionState::OnFinishMove);
    system->RegisterCallback(this, 0, flags, &PredictionState::OnPredictionGetUserCmd);
    system->RegisterCallback(this, INT_MIN, flags, &PredictionState::OnPreRunCommand);
    system->RegisterCallback(this, INT_MAX, flags, &PredictionState::OnPostRunCommand);
    system->RegisterCallback(this, INT_MIN, flags, &PredictionState::OnPrePrediction);
    system->RegisterCallback(this, INT_MAX, flags, &PredictionState::OnPostPrediction);
    system->RegisterCallback(this, INT_MIN, flags, &PredictionState::OnPrePlayerPostThink);
    system->RegisterCallback(this, INT_MAX, flags, &PredictionState::OnPostPlayerPostThink);
    system->RegisterCallback(this, 1, flags, &PredictionState::OnReadPacketEntities);
}

void PredictionState::OnPrePrediction(hk::RunPrediction& event) {
    predictionCommand = event.outgoingCommand;
    restoredCommand = -1;
}
void PredictionState::OnPostPrediction(hk::RunPrediction& event) {
    predictionCommand = 0;
    needsRestore = true;
    BackupToCommandHistory(event.outgoingCommand);
}
void PredictionState::OnPostRunCommand(hk::RunCommand&) {
    if (!predicting) sdk::GetLocalPlayer();
}
void PredictionState::OnPreRunCommand(hk::RunCommand& event) {
    if (predicting || event.player != sdk::GetLocalPlayer()) return;
    const int command = event.command->commandNumber;
    if (auto* local = g_replicatedState->GetLocalPlayer()) {
        if (restoredCommand == -1) {
            local->RestoreEntityToPredictedFrame(command - 1);
            restoredCommand = command - 1;
        }
        local->PreMove(event.command);
    }
    auto* context = g_serverState->GetCommandContext(command);
    if (context && (context->flags & 4)) {
        callEntityMethod(event.player, sdk::BaseEntity::m_ResetLatched);
        event.callOriginal = false;
    }
}
void PredictionState::OnPrePlayerPostThink(hk::PlayerPostThink& event) {
    if (!predicting) return;
    if (skipPostThink) event.callOriginal = false;
    else if (auto* weapon = activeWeapon(event.player))
        weapon->GetLastFireBulletTime() = std::numeric_limits<float>::max();
}
void PredictionState::OnPostPlayerPostThink(hk::PlayerPostThink& event) {
    if (predicting) {
        if (auto* weapon = activeWeapon(event.player)) weapon->GetLastFireBulletTime() = 0;
    } else if (auto* local = g_replicatedState->GetLocalPlayer()) {
        local->ResimulatePredictedFrame(event.player->Property<int>(sdk::BasePlayer::m_CommandContext + 104));
    }
}
void PredictionState::OnPredictionGetUserCmd(hk::GetUserCmd& event) {
    if (!predictionCommand || event.commandNumber > predictionCommand) return;
    BackupToCommandHistory(event.commandNumber - 1);
    if (auto* player = sdk::GetLocalPlayer()) {
        if (auto* context = g_serverState->GetCommandContext(event.commandNumber))
            player->Property<int>(sdk::BasePlayer::__prop_GetTickBase) = context->tickBase - ((context->flags & 4) == 0);
    }
}
void PredictionState::OnReadPacketEntities(hk::ReadPacketEntities&) {
    const int command = sdk::GetClientState()->CommandField(sdk::BaseClientState::lastoutgoingcommand + 16);
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) return;
    StaticVector<sdk::BaseEntity*, 16> current;
    FindDescMapPredictables(player, current);
    for (auto* entity : current) {
        auto it = predictables.find(entity);
        if (it == predictables.end()) continue;
        auto& entry = it->second.history[command];
        if (entry.command == command)
            entry.snapshot.TransferData(entity, PredictionCopy::Restore | PredictionCopy::CompareNetworked);
    }
}

void PredictionState::UpdateTickTime(LocalMoveBase& move) {
    auto& tickBase = move.player->Property<int>(sdk::BasePlayer::__prop_GetTickBase);
    tickBase = g_serverState->GetTickBase();
    auto& globals = sdk::GlobalVars::Client();
    globals.curtime = move.player->GetTimeBase();
    globals.frametime = globals.interval_per_tick;
    g_replicatedState->SetServerTick(g_serverState->GetServerTick());
    g_replicatedState->SetTickBase(tickBase);
}
void PredictionState::PredictPlayerPostThink(LocalFinishMove& move) {
    predicting = true;
    PerfTimer timer;
    move.player->Property<int>(move.player->__offset_GetButtons()) = move.command->buttons;
    callEntityMethod(move.player, sdk::BasePlayer::m_PostThink);
    elapsedSeconds += timer.GetElapsedSeconds();
    ranPostThink = true;
    predicting = false;
}
void PredictionState::PredictPlayerTick(LocalPostMove& move, bool skipThink) {
    auto& globals = sdk::GlobalVars::Client();
    auto& tickBase = move.player->Property<int>(sdk::BasePlayer::__prop_GetTickBase);
    const int previousTick = tickBase;
    const float previousTime = globals.curtime;
    const bool wasPredicted = move.command->hasBeenPredicted;
    PerfTimer timer;
    UpdateTickTime(move);
    predicting = true;
    skipPostThink = skipThink;
    for (auto& [entity, data] : predictables) entity->Property<int>(sdk::BaseEntity::m_nSimulationTick) = -1;
    auto* prediction = sdk::Prediction::Get();
    prediction->vtable->runCommand(prediction, move.player, move.command, sdk::GetMoveHelper());
    move.player->Property<int>(sdk::BaseEntity::m_nSimulationTick) = globals.tickcount;
    InvalidatePredictablesPhysics(move);
    for (auto& [entity, data] : predictables) callEntityMethod(entity, sdk::BaseEntity::m_PhysicsSimulate);
    for (auto& [entity, data] : predictables) entity->Property<int>(sdk::BaseEntity::m_nSimulationTick) = -1;
    predicting = skipPostThink = false;
    ranPostThink = !skipThink;
    elapsedSeconds += timer.GetElapsedSeconds();
    tickBase = previousTick;
    globals.curtime = previousTime;
    move.command->hasBeenPredicted = wasPredicted;
}
void PredictionState::RestoreClientPredictionState(LocalMoveBase& move) {
    PerfTimer timer;
    auto* prediction = sdk::Prediction::Get();
    prediction->RestoreOriginalEntityState(0);
    auto* player = move.player;
    originalOrigin = player->vtable->getAbsOrigin(player);
    originalVelocity = player->Property<Vector3>(player->__offset_GetAbsVelocity());
    originalVelocityModifier = player->Property<float>(sdk::CSPlayer::__prop_GetVelocityModifier);
    originalStamina = player->Property<float>(sdk::CSPlayer::__prop_GetStamina);
    if (prediction->commandsPredicted > 0) {
        prediction->RestoreEntityToPredictedFrame(0, prediction->commandsPredicted - 1);
        if (auto* local = g_replicatedState->GetLocalPlayer()) {
            const int command = move.command->commandNumber - 1;
            local->RestoreEntityToPredictedFrame(command);
            restoredCommand = command;
        }
    } else {
        auto* state = sdk::GetClientState();
        const int delta = state->CommandField(sdk::BaseClientState::m_nDeltaTick);
        if (delta >= 0) {
            const int outgoing = state->CommandField(sdk::BaseClientState::lastoutgoingcommand)
                               + state->CommandField(sdk::BaseClientState::chokedcommands);
            prediction->vtable->update(prediction, delta, delta > 0,
                                       state->CommandField(sdk::BaseClientState::last_command_ack), outgoing);
        }
    }
    elapsedSeconds += timer.GetElapsedSeconds();
    InvalidatePredictablesPhysics(move);
}

void PredictionState::OnPreMove(LocalPreMove& move) {
    if (needsRestore) {
        RestoreClientPredictionState(move);
        needsRestore = false;
    }
    auto* prediction = sdk::Prediction::Get();
    prediction->inPrediction = true;
    prediction->firstTimePredicted = false;
    for (auto* system = sdk::GetPredictionSystems(); system; system = system->next) system->suppressEvents = true;
    auto* helper = sdk::GetMoveHelper();
    helper->vtable->setHost(helper, move.player);
    elapsedSeconds = 0;
    UpdateTickTime(move);
    PredictEnemyAttacks(move);
    PredictFlinchState(move);
    auto* player = move.player;
    buttons = player->Property<int>(player->__offset_GetButtons());
    oldButtons = player->Property<int>(player->__offset_GetOldButtons());
    lastButtons = player->Property<int>(player->__offset_GetButtonsLast());
    pressedButtons = player->Property<int>(player->__offset_GetButtonsPressed());
    releasedButtons = player->Property<int>(player->__offset_GetButtonsReleased());
}
void PredictionState::OnPostMove(LocalPostMove& move) {
    UpdateTickTime(move);
    BackupToPreMove(move);
    if (auto* local = g_replicatedState->GetLocalPlayer()) local->PreMove(move.command);
    auto* player = move.player;
    preTickOrigin = player->vtable->getAbsOrigin(player);
    PredictPlayerTick(move, true);
    postTickOrigin = player->vtable->getAbsOrigin(player);
    g_localWeapon->UpdateWeaponFireVars(move, player->GetTimeBase(), false);
    adjustedOrigin.x += postTickOrigin.x - preTickOrigin.x;
    adjustedOrigin.y += postTickOrigin.y - preTickOrigin.y;
    adjustedOrigin.z += postTickOrigin.z - preTickOrigin.z;
    if (auto* local = g_replicatedState->GetLocalPlayer()) {
        local->PostMove(move.command);
        move.eyePosition = local->eyePosition;
    } else {
        const auto& origin = player->vtable->getAbsOrigin(player);
        const auto offset = player->ReplicateViewOffset();
        move.eyePosition = {origin.x + offset.x, origin.y + offset.y, origin.z + offset.z};
    }
    const auto& origin = player->vtable->getAbsOrigin(player);
    adjustedEye = {(move.eyePosition.x - origin.x) + adjustedOrigin.x,
                   (move.eyePosition.y - origin.y) + adjustedOrigin.y,
                   (move.eyePosition.z - origin.z) + adjustedOrigin.z};
}
void PredictionState::OnFinishMove(LocalFinishMove& move) {
    if (move.restorePreMove) {
        RestoreToPreMove(move);
    } else {
        UpdateTickTime(move);
        g_localMovement->FixMovement(move);
        g_localMovement->FixMovementButtons(move);
        lastButtons = buttons;
        buttons = move.command->buttons;
        const int changed = buttons ^ lastButtons;
        pressedButtons = changed & buttons;
        releasedButtons = changed & ~buttons;
        oldButtons = (buttons & 4) ? buttons | 0x400000 : buttons;
        auto* player = move.player;
        player->Property<int>(player->__offset_GetButtons()) = buttons;
        player->Property<int>(player->__offset_GetOldButtons()) = oldButtons;
        player->Property<int>(player->__offset_GetButtonsLast()) = lastButtons;
        player->Property<int>(player->__offset_GetButtonsPressed()) = pressedButtons;
        player->Property<int>(player->__offset_GetButtonsReleased()) = releasedButtons;
        if (!ranPostThink) PredictPlayerPostThink(move);
        auto& tickBase = player->Property<int>(sdk::BasePlayer::__prop_GetTickBase);
        if (auto* local = g_replicatedState->GetLocalPlayer()) {
            auto angles = move.command->viewAngles;
            if (g_localWeapon->IsViewAnglesLocked()) angles = g_localWeapon->GetViewAnglesLock();
            if (std::abs(static_cast<long long>(tickBase) - lastAnimationTick) > 64) lastAnimationTick = tickBase;
            bool update = true;
            if (move.sendPacket) {
                update = lastAnimationTick < tickBase + 1;
                if (update) lastAnimationTick = tickBase + 1;
                if (move.suppressAnimationUpdate) update = false;
            }
            local->PostThink(move.commandNumber, angles, move.sendPacket, update, true);
        }
        ++tickBase;
    }
    BackupToPostMove(move);
    auto* helper = sdk::GetMoveHelper();
    helper->vtable->setHost(helper, nullptr);
    for (auto* system = sdk::GetPredictionSystems(); system; system = system->next) system->suppressEvents = false;
    sdk::Prediction::Get()->inPrediction = false;
}
}
