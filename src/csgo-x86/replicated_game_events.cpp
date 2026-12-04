#include "replicated_record.hpp"
#include "common_ui.hpp"
#include "eventlog.hpp"
#include "tracehitchance.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <atomic>

namespace aw::csgo::mod::impl {
namespace {
template<class Interface> sdk::BaseEntity* baseEntity(Interface* part) {
    auto* unknown = part->vtable->getUnknown(part);
    return unknown->vtable->getBaseEntity(unknown);
}
void markBoneCache(sdk::CSPlayer* player, int mask) {
    player->Property<int>(sdk::BaseAnimating::m_nMostRecentModelBoneCounter) = *sdk::BaseAnimating::g_iModelBoneCounter;
    player->Property<float>(sdk::BaseAnimating::m_flLastBoneSetupTime) = sdk::GlobalVars::Client().curtime;
    player->Property<int>(sdk::BaseAnimating::m_BoneSetupMutex - 8) = mask;
    player->Property<int>(sdk::BaseAnimating::m_BoneSetupMutex - 4) = mask;
}
}
void ReplicatedGameState::OnRemoveEntity(hk::OnRemoveEntityCallback& event) { RemovePlayer(event.entity); }
void ReplicatedGameState::OnAnimLayerVar(hk::AnimLayerVar& event) {
    auto* entity = event.ownerLayer->owner;
    if (entity && entity->IsA<sdk::CSPlayer>(true)) {
        if (auto* entry = GetPlayer(static_cast<sdk::CSPlayer*>(entity))) entry->AnimLayerUpdate(event);
    }
}
void ReplicatedGameState::OnGroundAccelLinearFracLastTime(hk::GroundAccelLinearFracLastTime& event) {
    if (auto* enemy = GetEnemyPlayer(event.player)) enemy->GroundAccelLinearFracUpdate(event);
}
void ReplicatedGameState::OnLatchInterpVars(hk::PlayerLatchInterpVars& event) {
    if (event.player == sdk::GetLocalPlayer() || event.flags != 2) return;
    const auto& globals = sdk::GlobalVars::Client();
    auto& time = event.player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    const float window = globals.interval_per_tick * 2;
    time = std::clamp(time, globals.curtime - window, globals.curtime + window);
}
void ReplicatedGameState::OnGameEvent(hk::GameEvent& event) {
    if (event.nameHash == 1225408886u) {
        for (auto& [entity, entry] : players) entry->updates = 0;
    }
}
void ReplicatedGameState::OnPostDataUpdateStart(hk::PlayerPostDataUpdate& event) {
    auto* entity = baseEntity(event.networkable);
    if (!entity || entity != sdk::GetLocalPlayer()) return;
    if (auto* local = GetLocalPlayer()) {
        const auto& angles = entity->vtable->getAbsAngles(entity);
        local->preUpdateAngles = {angles.x, angles.y, angles.z};
    }
}
void ReplicatedGameState::OnPostDataUpdateEnd(hk::PlayerPostDataUpdate& event) {
    auto* entity = baseEntity(event.networkable);
    if (!entity) return;
    auto* local = sdk::GetLocalPlayer();
    auto* localEntry = GetLocalPlayer();
    if (entity == local && localEntry) {
        sdk::BaseEntity::m_SetAbsAngles(entity, localEntry->preUpdateAngles);
        entity->Property<EulerAngles>(entity->__offset_GetNetworkAngles()) = localEntry->preUpdateAngles;
    }
    auto* engine = sdk::EngineClient::Get();
    if (engine->vtable->isPlayingDemo(engine) || !entity->IsA<sdk::CSPlayer>(true) ||
        (entity != sdk::GetLocalPlayer() && entity->GetTeamNumber() <= 1)) {
        RemovePlayer(entity);
        return;
    }
    auto* player = static_cast<sdk::CSPlayer*>(entity);
    auto* entry = GetPlayer(player);
    if (!entry) {
        entry = AddPlayer(player);
    } else {
        if ((entry->GetType() == ReplicatedType::Local) != (player == local)) entry = AddPlayer(player);
        if (entry->GetType() != ReplicatedType::Local &&
            (local && local->IsEnemyTo(player)) != (entry->GetType() == ReplicatedType::Enemy)) entry = AddPlayer(player);
    }
    PerfTimer timer;
    entry->PostDataUpdate(event.updateType);
    frameTime += timer.GetElapsedSeconds();
}
void ReplicatedGameState::OnReadPacketEntities(hk::ReadPacketEntities& event) {
    frameTime = 0;
    auto* frame = event.update->frame;
    auto* list = sdk::ClientEntityList::Get();
    auto* cache = list->vtable->getEntityCache(list);
    for (auto& [player, entry] : players) {
        if (entry->GetType() == ReplicatedType::Local) continue;
        const int index = player->networkable.vtable->entityIndex(&player->networkable);
        if (!cache[index].networkable || !cache[index].dormant) continue;
        if (entry->GetType() == ReplicatedType::Enemy) static_cast<ReplicatedEnemyPlayer*>(entry.get())->history.count = 0;
        if (frame->transmitted[index >> 5] & (1u << (index & 31))) entry->updates = 0;
    }
}
void ReplicatedGameState::OnPostNetworkDataReceived(hk::PostNetworkDataReceived&) {
    UpdateTimes();
    auto* resource = sdk::PlayerResource::Get();
    if (!resource) return;
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* list = sdk::ClientEntityList::Get();
        auto* entity = list->vtable->getClientEntity(list, index);
        if (!entity || !entity->IsA<sdk::CSPlayer>(true)) continue;
        auto* player = static_cast<sdk::CSPlayer*>(entity);
        const bool alive = player->networkable.vtable->isDormant(&player->networkable)
            ? resource->Property<bool>(sdk::PlayerResource::__prop_IsAlive + index) : player->IsAlive();
        if (!alive) {
            if (auto* entry = GetPlayer(player)) entry->lastDeadServerTime = serverTime;
        }
    }
}
void ReplicatedGameState::OnSetupBonesStart(hk::PlayerSetupBones& event) {
    if (!g_ragebot->IsActive(nullptr)) return;
    auto* player = static_cast<sdk::CSPlayer*>(baseEntity(event.renderable));
    if (auto* entry = GetPlayer(player)) {
        if (player->Property<int>(sdk::BaseAnimating::m_nMostRecentModelBoneCounter) != *sdk::BaseAnimating::g_iModelBoneCounter)
            entry->cacheFrame = 0;
        markBoneCache(player, 0xfffff);
    }
}
void ReplicatedGameState::OnSetupBonesEnd(hk::PlayerSetupBones& event) {
    if (!g_ragebot->IsActive(nullptr)) return;
    auto* player = static_cast<sdk::CSPlayer*>(baseEntity(event.renderable));
    auto* entry = GetPlayer(player);
    if (!entry) return;
    sdk::BaseAnimating::m_LockBoneSetup(player);
    auto* cached = player->Property<Matrix3x4*>(sdk::BaseAnimating::__prop_GetCachedBoneData);
    const int count = player->Property<int>(sdk::BaseAnimating::__prop_GetCachedBoneData + 12);
    if (player->GetStudioHdr() && cached && count > 0) {
        entry->SetupBones(event.output, event.count, event.mask);
        std::copy_n(entry->cachedBones.begin(), count, cached);
        auto* attachments = player->Property<sdk::AttachmentData*>(sdk::BaseAnimating::__prop_GetAttachment);
        const int n = player->Property<int>(sdk::BaseAnimating::__prop_GetAttachment + 12);
        std::copy_n(entry->attachments.begin(), std::min(n, static_cast<int>(entry->attachments.size())), attachments);
        markBoneCache(player, entry->cachedMask);
    }
    auto& depth = player->Property<int>(sdk::BaseAnimating::m_BoneSetupMutex + 8);
    if (!--depth) player->Property<std::atomic<int>>(sdk::BaseAnimating::m_BoneSetupMutex + 4).exchange(0);
}
void ReplicatedGameState::OnFrameEnd(hk::FrameEnd&) { UpdateLagCompensationVar(); }
void ReplicatedGameState::UpdateLagCompensationVar() {
    auto* engine = sdk::EngineClient::Get();
    bool canConfigure = !engine->vtable->isInGame(engine);
    bool onTeam = false;
    if (auto* local = sdk::GetLocalPlayer()) {
        if (local->GetTeamNumber() == 1) canConfigure = true;
        else onTeam = true;
    }
    const double now = GetRealTime();
    if (now > nextLagCheck) {
        nextLagCheck = now + 1;
        if (canConfigure) {
            const int rate = sdk::sv_maxupdaterate->SilentGetInt();
            const int ratio = sdk::sv_client_min_interp_ratio->SilentGetInt();
            if (sdk::cl_interp_ratio->SilentGetInt() > ratio || sdk::cl_updaterate->SilentGetInt() < rate) {
                sdk::cl_updaterate->SetValue(rate);
                sdk::cl_interp_ratio->SetValue(ratio);
                sdk::cl_interp->SetValue(rate >= 1 && rate <= 128 ? static_cast<float>(ratio) / rate : 0.0f);
            }
        }
        const bool futureAim = g_menuRagebot->IsMasterEnabled() && g_menuRageAimbot->futureAim->GetValue();
        if (futureAim == sdk::cl_lagcompensation->SilentGetBool()) {
            if (onTeam) engine->vtable->clientCmdUnrestricted(engine, "jointeam 1", true);
            if (futureAim || canConfigure) {
                engine->vtable->clientCmdUnrestricted(engine, futureAim ? "cl_lagcompensation 0" : "cl_lagcompensation 1", true);
                g_eventLogs->Msg({30, 255, 30, 0}, futureAim ? "Future Aim has been enabled." : "Future Aim has been disabled.");
            }
        }
    }
    lagCompensation = sdk::cl_lagcompensation->SilentGetBool();
}
}
