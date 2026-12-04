#include "replicated_record.hpp"
#include "common_modules.hpp"
#include "shotlog.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/netvarcompress.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/vis_chams_builder.hpp"
#include "../csgo-ui-x86/wnd_playerlist.hpp"
#include <cmath>
#include <cstring>

namespace aw::csgo::mod {
ReplicatedEnemyPlayer::ReplicatedEnemyPlayer(sdk::CSPlayer* entity)
    : ReplicatedPlayer(entity), history(this), left(&bones, entity), right(&bones, entity),
      predictedAnimation(&bones, entity) {
    layers.count = 13;
    for (int i = 0; i < layers.count; ++i) layers.layers[i].owner = entity;
    networkLowerBodyYaw = entity->Property<float>(sdk::CSPlayer::__prop_GetLowerBodyYawTarget);
}
ReplicatedType ReplicatedEnemyPlayer::GetType() { return ReplicatedType::Enemy; }
EulerAngles& ReplicatedEnemyPlayer::GetAbsAngles() { return modelAngles; }
EulerAngles& ReplicatedEnemyPlayer::GetEyeAngles() { return eyeAngles; }
std::array<float, 24>& ReplicatedEnemyPlayer::GetPoseParams() { return pose; }
ReplicatedAnimLayers& ReplicatedEnemyPlayer::GetAnimLayers() { return layers; }
void ReplicatedEnemyPlayer::AnimLayerUpdate(int index, sdk::RecvProxyData* data) {
    ReplicatedPlayer::AnimLayerUpdate(index, data);
    left.OnAnimLayerNetworked(index, data);
    right.OnAnimLayerNetworked(index, data);
}
void ReplicatedEnemyPlayer::GroundAccelLinearFracUpdate(hk::GroundAccelLinearFracLastTime& event) {
    std::memcpy(&groundAccelTime, &event.data->intValue, sizeof(groundAccelTime));
}
bool ReplicatedEnemyPlayer::IsResolverEnabled() {
    const int force = g_menuPlayerList->GetResolverForce(player);
    if (force > 0) return force == 1;
    if (g_menuLegitbot->IsMasterEnabled()) return g_menuLegitSemirage->resolver->GetValue();
    return g_menuRagebot->IsMasterEnabled() && g_menuRageAimbot->resolver->GetValue();
}
void ReplicatedEnemyPlayer::OverrideNetworkedState() {
    for (auto* state : {&animation, &left, &right}) state->ProcessNetworkedLayers(networkLayers, true);
    animation.lowerBodyYaw = left.lowerBodyYaw = right.lowerBodyYaw = networkLowerBodyYaw;
}
void ReplicatedEnemyPlayer::SetupResolveCase(int which) {
    auto& state = which == 0 ? animation : (which == -1 ? left : right);
    eyeAngles = which == 0 ? centerEye : (which == -1 ? leftEye : rightEye);
    modelAngles = state.angles;
    pose = state.pose;
    layers = state.layers;
}
void ReplicatedEnemyPlayer::ResolveDefaultState() {
    OverrideNetworkedState();
    centerEye = leftEye = rightEye = networkAngles;
    SetupResolveCase(0);
}
void ReplicatedEnemyPlayer::OnShotFire(ShotLog* shot) {
    shot->resolveIndex = shotIndex;
    shotIndex = (shotIndex + 1) % 3;
    shotTimeout = g_replicatedState->GetServerTime() + 6.0f;
    resolveCase = cases[shotIndex];
    SetupResolveCase(resolveCase);
}
void ReplicatedEnemyPlayer::OnShotAck(ShotLog* shot) {
    if (shot->acknowledgedHit && shotTimeout > g_replicatedState->GetServerTime()) {
        shotIndex = shot->resolveIndex;
        resolveCase = cases[shotIndex % 3];
        SetupResolveCase(resolveCase);
    }
}
void ReplicatedEnemyPlayer::ResolveState() {
    std::array<float, 3> error{};
    const ReplicatedAnimState* states[]{&animation, &left, &right};
    for (int i = 0; i < networkLayers.count; ++i) {
        const auto& received = networkLayers.layers[i];
        for (int side = 0; side < 3; ++side) {
            const auto& layer = states[side]->layers.layers[i];
            auto score = [&](int prop, float simulated, float actual, float weight) {
                if (sdk::NetVarCompressFloat(g_animLayerProps.props[prop], simulated) != actual)
                    error[side] += std::fabs(actual - simulated) * weight;
            };
            score(1, layer.cycle, received.cycle, 1);
            score(2, layer.playbackRate, received.playbackRate, 1);
            score(4, layer.weight, received.weight, 1);
            score(5, layer.weightRate, received.weightRate, 0.03125f);
        }
    }
    OverrideNetworkedState();
    if (bones.velocity.LengthSqr2D() > 16) {
        if (bones.previousVelocity.LengthSqr2D() < 16) {
            layerErrors.fill(0);
            shotTimeout = 0;
        }
        for (int i = 0; i < 3; ++i) layerErrors[i] += error[i];
    }
    if (shotTimeout <= g_replicatedState->GetServerTime()) {
        if (layerErrors[2] > layerErrors[0] && layerErrors[1] > layerErrors[0]) cases = {1, -1, 0};
        else if (layerErrors[2] <= layerErrors[1]) cases = {-1, 0, 1};
        else cases = {1, 0, -1};
        shotIndex = 2;
        resolveCase = cases[shotIndex];
    }
    SetupResolveCase(resolveCase);
}
void ReplicatedEnemyPlayer::SimulateAnimState(bool resolve) {
    centerEye = leftEye = rightEye = networkAngles;
    if (resolve) {
        leftEye.yaw -= 116;
        rightEye.yaw += 116;
        if (g_menuRageAimbot->resolver->GetValue() != 2) {
            leftEye.roll = 45;
            rightEye.roll = -45;
        }
        if (history.Size() >= 3) {
            const float previousYaw = history.FromNewest(1).eyeAngles.yaw;
            if (AngleDiff(history.FromNewest(0).eyeAngles.yaw, previousYaw) > 20 &&
                AngleDiff(previousYaw, history.FromNewest(2).eyeAngles.yaw) < -20)
                std::swap(leftEye, rightEye);
        }
    }
    const float start = simulationTime - simulationDelta;
    const float interval = sdk::GlobalVars::Client().interval_per_tick;
    for (float time = start + interval; time <= simulationTime; time += interval) {
        const float fraction = (time - start) * (1.0f / simulationDelta);
        const auto& from = bones.previousVelocity;
        const auto& to = bones.estimatedVelocity;
        bones.velocity = {from.x + (to.x - from.x) * fraction, from.y + (to.y - from.y) * fraction,
                          from.z + (to.z - from.z) * fraction};
        bones.simulationTime = time;
        animation.Update(centerEye.yaw, centerEye.pitch);
        bones.SetupBones_DispatchOnly(animation.layers);
        if (resolve) {
            const auto& l = fraction >= 1 ? centerEye : leftEye;
            const auto& r = fraction >= 1 ? centerEye : rightEye;
            left.Update(l.yaw, l.pitch);
            right.Update(r.yaw, r.pitch);
            bones.SetupBones_DispatchOnly(left.layers);
            bones.SetupBones_DispatchOnly(right.layers);
        }
    }
}
bool ReplicatedEnemyPlayer::SimulateDataUpdate() {
    if (updates <= 0) {
        ResolveDefaultState();
        return false;
    }
    const bool resolve = IsResolverEnabled();
    SimulateAnimState(resolve);
    if (resolve) ResolveState();
    else ResolveDefaultState();
    return true;
}
bool ReplicatedEnemyPlayer::PostDataUpdateStart() {
    if (!ReplicatedPlayer::PostDataUpdateStart()) {
        history.count = 0;
        return false;
    }
    if (!updates) {
        left.OnEnterPVS(player);
        right.OnEnterPVS(player);
        layerErrors.fill(0);
        shotIndex = resolveCase = 0;
        shotTimeout = 0;
    }
    const auto& globals = sdk::GlobalVars::Client();
    const int index = player->networkable.vtable->entityIndex(&player->networkable);
    const int staggered = globals.tickcount - index % globals.timestampRandomizeWindow;
    const int base = staggered - staggered % globals.timestampNetworkingBase;
    float time = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    const int tick = static_cast<int>(time / globals.interval_per_tick + 0.5f);
    networkTick = tick >= base ? static_cast<unsigned char>(tick - base) : 0;
    if (!networkTick && groundAccelTime != 0) {
        time = groundAccelTime;
        networkTick = 1;
    }
    if (networkTick) lastNetworkTime = time;
    if (time == simulationTime) return false;
    const int server = sdk::GetClientState()->serverTick;
    const float delta = time >= simulationTime + globals.interval_per_tick ? time - simulationTime
                                   : (server - lastServerTick) * globals.interval_per_tick;
    simulationDelta = g_replicatedState->ClampSimulationTimeDelta(delta);
    lastServerTick = server;
    simulationTime = time;
    networkAngles = player->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles);
    networkAngles.roll = 0;
    networkLowerBodyYaw = player->Property<float>(sdk::CSPlayer::__prop_GetLowerBodyYawTarget);
    return true;
}
void ReplicatedEnemyPlayer::PostDataUpdateEnd() {
    ReplicatedPlayer::PostDataUpdateEnd();
    groundAccelTime = 0;
}
void ReplicatedEnemyPlayer::PostDataUpdate(sdk::DataUpdateType) {
    if (!PostDataUpdateStart()) return;
    ReplicatedPlayerLock lock(&bones, player, simulationDelta, simulationTime);
    if (SimulateDataUpdate()) {
        auto* newest = history.Newest();
        const float server = lastServerTick * sdk::GlobalVars::Client().interval_per_tick;
        bool append = networkTick && (!newest || newest->simulationTime < simulationTime);
        if (!append) append = !newest || server > lastNetworkTime + 1.0f;
        if (updates && append) {
            history.cachedTimeBase = history.cachedServerTime = 0;
            auto& record = history.records[history.count++ & 31];
            record.flags = 0;
            record.simulationTime = simulationTime;
            record.serverTime = server;
            record.realTime = GetRealTime();
            record.origin = bones.origin;
            record.velocity = bones.velocity;
            record.eyeAngles = centerEye;
            record.playerFlags = player->Property<int>(sdk::BasePlayer::__prop_GetFlags);
            record.duckAmount = player->Property<float>(sdk::BasePlayer::__prop_GetDuckAmount);
            bones.SetupBones(bones.origin, modelAngles, eyeAngles, pose, layers, record.matrices[0].data(), 0x300);
            record.resolveCase = resolveCase;
            if (g_menuVisualsChams->backtrack->IsEnabled() || g_menuVisualsChams->onShot->IsEnabled() ||
                g_commonLua->GetDrawModelCallbacks(false, true, false, true)) {
                record.flags |= 2;
                bones.SetupBones(bones.origin, modelAngles, eyeAngles, pose, layers, record.matrices[3].data(), 0xfff00);
            }
            if (IsResolverEnabled()) {
                record.flags |= 1;
                bones.SetupBones(bones.origin, left.angles, leftEye, left.pose, left.layers, record.matrices[1].data(), 0x300);
                bones.SetupBones(bones.origin, right.angles, rightEye, right.pose, right.layers, record.matrices[2].data(), 0x300);
            }
        }
    }
    PostDataUpdateEnd();
}
void ReplicatedEnemyPlayer::UpdateResolveRecord(ReplicatedRecord* record) {
    if (record->resolveCase == resolveCase) return;
    record->resolveCase = resolveCase;
    ReplicatedPlayerLock lock(&bones, player, 0, 0);
    bones.SetupBones(bones.origin, modelAngles, eyeAngles, pose, layers, record->matrices[0].data(), 0x300);
}
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(ReplicatedEnemyPlayer) == 0x192650);
#endif
}
