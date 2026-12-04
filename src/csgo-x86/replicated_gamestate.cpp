#include "replicated_record.hpp"
#include "clientservernetinfo.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/modelinfo.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <cmath>

namespace aw {
template<> csgo::mod::ReplicatedGameState* ModuleWithFactory<csgo::mod::ReplicatedGameState>::CreateModule() {
    return new csgo::mod::impl::ReplicatedGameState();
}
}
namespace aw::csgo::mod {
ReplicatedGameState* g_replicatedState;
namespace impl {
ReplicatedGameState::ReplicatedGameState() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    const auto flags = CallbackFlags::Default;
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnRemoveEntity);
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnAnimLayerVar);
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnGroundAccelLinearFracLastTime);
    system->RegisterCallback(this, -1, flags, &ReplicatedGameState::OnPostDataUpdateStart);
    system->RegisterCallback(this, 1, flags, &ReplicatedGameState::OnPostDataUpdateEnd);
    system->RegisterCallback(this, -1, flags, &ReplicatedGameState::OnSetupBonesStart);
    system->RegisterCallback(this, 1, flags, &ReplicatedGameState::OnSetupBonesEnd);
    system->RegisterCallback(this, -1, flags, &ReplicatedGameState::OnLatchInterpVars);
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnGameEvent);
    system->RegisterCallback(this, -1, flags, &ReplicatedGameState::OnPreDrawModel);
    system->RegisterCallback(this, 2, flags, &ReplicatedGameState::OnPostDrawModel);
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnFrameEnd);
    system->RegisterCallback(this, -1, flags, &ReplicatedGameState::OnPostViewDrawScene);
    system->RegisterCallback(this, 1, flags, &ReplicatedGameState::OnReadPacketEntities);
    system->RegisterCallback(this, 0, flags, &ReplicatedGameState::OnPostNetworkDataReceived);
}
ReplicatedPlayer* ReplicatedGameState::AddPlayer(sdk::CSPlayer* entity) {
    auto* local = sdk::GetLocalPlayer();
    std::unique_ptr<ReplicatedPlayer> entry;
    if (entity == local) entry = std::make_unique<ReplicatedLocalPlayer>(entity);
    else if (local && local->IsEnemyTo(entity)) entry = std::make_unique<ReplicatedEnemyPlayer>(entity);
    else entry = std::make_unique<ReplicatedTeamPlayer>(entity);
    players[entity] = std::move(entry);
    return players[entity].get();
}
void ReplicatedGameState::RemovePlayer(sdk::BaseEntity* entity) {
    players.erase(reinterpret_cast<sdk::CSPlayer*>(entity));
}
ReplicatedPlayer* ReplicatedGameState::GetPlayer(sdk::CSPlayer* entity) {
    if (!entity) return nullptr;
    const auto it = players.find(entity);
    return it == players.end() ? nullptr : it->second.get();
}
ReplicatedLocalPlayer* ReplicatedGameState::GetLocalPlayer() {
    auto* local = sdk::GetLocalPlayer();
    auto* entry = local ? GetPlayer(local) : nullptr;
    return entry && entry->GetType() == ReplicatedType::Local ? static_cast<ReplicatedLocalPlayer*>(entry) : nullptr;
}
ReplicatedTeamPlayer* ReplicatedGameState::GetTeamPlayer(sdk::CSPlayer* entity) {
    auto* entry = GetPlayer(entity);
    return entry && entry->GetType() == ReplicatedType::Team ? static_cast<ReplicatedTeamPlayer*>(entry) : nullptr;
}
ReplicatedEnemyPlayer* ReplicatedGameState::GetEnemyPlayer(sdk::CSPlayer* entity) {
    auto* entry = GetPlayer(entity);
    return entry && entry->GetType() == ReplicatedType::Enemy ? static_cast<ReplicatedEnemyPlayer*>(entry) : nullptr;
}
const ReplicatedGameState::Players& ReplicatedGameState::GetAllPlayers() { return players; }
float ReplicatedGameState::GetCorrectTime() { return correctTime; }
float ReplicatedGameState::GetFrameTime() { return frameTime; }
float ReplicatedGameState::GetLerpTime() { return lerpTime; }
float ReplicatedGameState::GetMaxUnlag() { return maxUnlag; }
int ReplicatedGameState::GetServerTick() { return serverTick; }
float ReplicatedGameState::GetServerTime() { return serverTime; }
int ReplicatedGameState::GetTickBase() { return tickBase; }
float ReplicatedGameState::GetTimeBase() { return timeBase; }
bool ReplicatedGameState::IsLagCompensationDisabled() { return !lagCompensation; }
int ReplicatedGameState::GetMaxChokeCmds() {
    return 1 + g_serverState->GetMaxUserCmdProcessTicks();
}
int ReplicatedGameState::GetTickCountForSimulationTime(float time) {
    return static_cast<int>((time + GetLerpTime()) / sdk::GlobalVars::Client().interval_per_tick + 0.5f);
}
float ReplicatedGameState::ClampSimulationTimeDelta(float delta) {
    const float interval = sdk::GlobalVars::Client().interval_per_tick;
    const float limit = GetMaxChokeCmds() * interval;
    return limit >= delta ? std::max(interval, delta) : limit;
}
void ReplicatedGameState::SetServerTick(int tick) {
    serverTick = tick;
    serverTime = tick * sdk::GlobalVars::Client().interval_per_tick;
}
void ReplicatedGameState::SetTickBase(int tick) {
    tickBase = tick;
    timeBase = tick * sdk::GlobalVars::Client().interval_per_tick;
}
const std::vector<ReplicatedGameState::ShotMatrix>& ReplicatedGameState::GetShotMatrices() { return shots; }
void ReplicatedGameState::LogShotMatrix(sdk::BasePlayer* player, Matrix3x4* matrices) {
    if (shots.size() > 16) shots.erase(shots.begin(), shots.end() - 16);
    shots.resize(shots.size() + 1);
    auto& shot = shots.back();
    auto* info = sdk::ModelInfo::Get();
    const void* model = player->renderable.vtable->getModel(&player->renderable);
    shot.modelHandle = info->vtable->getCacheHandle(info, model);
    shot.realtime = sdk::GlobalVars::Client().realtime;
    std::copy_n(matrices, shot.matrices.size(), shot.matrices.begin());
}
void ReplicatedGameState::UpdateTimes() {
    const float ratio = static_cast<float>(sdk::cl_interp_ratio->SilentGetInt());
    const float rate = static_cast<float>(sdk::cl_updaterate->SilentGetInt());
    const float boundedRatio = std::min(std::max(ratio, sdk::sv_client_min_interp_ratio->SilentGetFloat()),
                                        sdk::sv_client_max_interp_ratio->SilentGetFloat());
    const float boundedRate = std::min(std::max(rate, static_cast<float>(sdk::sv_minupdaterate->SilentGetInt())),
                                       static_cast<float>(sdk::sv_maxupdaterate->SilentGetInt()));
    lerpTime = std::fmax(boundedRatio / boundedRate, sdk::cl_interp->SilentGetFloat());
    maxUnlag = g_menuMiscEnhancement->maxUnlag->GetValue();
    const float latency = g_networkInfo->GetLatencyTime(LatencyType::Smoothed);
    correctTime = std::min(std::max(0.0f, latency + GetLerpTime()), maxUnlag);
}
}
}
