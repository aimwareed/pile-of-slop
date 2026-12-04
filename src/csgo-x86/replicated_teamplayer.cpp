#include "replicated_record.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"

namespace aw::csgo::mod {
ReplicatedTeamPlayer::ReplicatedTeamPlayer(sdk::CSPlayer* entity) : ReplicatedPlayer(entity) {}
ReplicatedType ReplicatedTeamPlayer::GetType() { return ReplicatedType::Team; }
bool ReplicatedTeamPlayer::PostDataUpdateStart() {
    if (!ReplicatedPlayer::PostDataUpdateStart()) return false;
    const float time = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    return !count || history[(count - 1) & 31].simulationTime != time;
}
void ReplicatedTeamPlayer::PostDataUpdate(sdk::DataUpdateType) {
    if (!PostDataUpdateStart()) return;
    const float time = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    float interval = sdk::GlobalVars::Client().interval_per_tick;
    if (count) {
        const float delta = time - history[(count - 1) & 31].simulationTime;
        interval = g_replicatedState->ClampSimulationTimeDelta(delta);
    }
    ReplicatedPlayerLock lock(&bones, player, interval, time);
    const auto& eye = player->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles);
    if (updates > 0) animation.Update(eye.yaw, eye.pitch);
    for (int i = 0; i < networkLayers.count; ++i) {
        const auto& source = networkLayers.layers[i];
        auto& target = animation.layers.layers[i];
        target.order = source.order;
        target.sequence = source.sequence;
        target.previousCycle = source.previousCycle;
        target.weight = source.weight;
        target.weightRate = source.weightRate;
        target.playbackRate = source.playbackRate;
        target.cycle = source.cycle;
    }
    bones.SetupBones_DispatchOnly(animation.layers);
    animation.lowerBodyYaw = player->Property<float>(sdk::CSPlayer::__prop_GetLowerBodyYawTarget);
    auto& record = history[count++ & 31];
    record.simulationTime = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    record.origin = player->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
    record.eyeAngles = eye;
    record.velocity = bones.velocity;
    PostDataUpdateEnd();
}
}
