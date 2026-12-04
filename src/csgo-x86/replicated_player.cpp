#include "replicated_player.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/weapon_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <cstdint>
#include <cstring>

namespace aw::csgo::mod {
ReplicatedPlayer::ReplicatedPlayer(sdk::CSPlayer* entity)
    : animation(&bones, entity) {
    handle = entity->vtable->getRefEHandle(entity);
    player = entity;
    ReplicatedPlayerLock lock(&bones, player, -1, -1);
    networkLayers.count = 13;
    for (int i = 0; i < networkLayers.count; ++i) {
        const auto* input = player->GetAnimLayer(i);
        if (!input) break;
        auto& layer = networkLayers.layers[i];
        layer.order = input->order;
        layer.sequence = input->sequence;
        layer.previousCycle = input->previousCycle;
        layer.weight = input->weight;
        layer.weightRate = input->weightRate;
        layer.playbackRate = input->playbackRate;
        layer.cycle = input->cycle;
        layer.owner = player;
    }
}
ReplicatedPlayer::~ReplicatedPlayer() = default;
Vector3& ReplicatedPlayer::GetAbsOrigin() { return bones.origin; }
EulerAngles& ReplicatedPlayer::GetAbsAngles() { return animation.angles; }
EulerAngles& ReplicatedPlayer::GetEyeAngles() { return player->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles); }
std::array<float, 24>& ReplicatedPlayer::GetPoseParams() { return animation.pose; }
ReplicatedAnimLayers& ReplicatedPlayer::GetAnimLayers() { return animation.layers; }
void ReplicatedPlayer::PostDataUpdate(sdk::DataUpdateType) {}
bool ReplicatedPlayer::PostDataUpdateStart() {
    if (!player->IsAlive()) {
        updates = 0;
        return false;
    }
    if (!updates) animation.OnEnterPVS(player);
    return true;
}
void ReplicatedPlayer::PostDataUpdateEnd() { ++updates; }
void ReplicatedPlayer::AnimLayerUpdate(hk::AnimLayerVar& event) {
    const auto bytes = reinterpret_cast<std::uintptr_t>(event.layer) -
                       reinterpret_cast<std::uintptr_t>(player->GetAnimLayer(0));
    const auto index = bytes / sizeof(sdk::AnimationLayer);
    if (index < 13) AnimLayerUpdate(static_cast<int>(index), event.data);
}
void ReplicatedPlayer::AnimLayerUpdate(int index, sdk::RecvProxyData* data) {
    auto* prop = data->prop;
    if (static_cast<unsigned int>(prop->GetType()) <= 1) {
        auto* dest = reinterpret_cast<std::byte*>(&networkLayers.layers[index]) + prop->offset;
        std::memcpy(dest, &data->intValue, sizeof(data->intValue));
    }
    animation.OnAnimLayerNetworked(index, data);
}
void ReplicatedPlayer::SetupBones(Matrix3x4* output, int count, int mask) {
    mask |= 0x80000;
    if (mask == -1) mask = previousMask;
    bool include = false;
    for (int bit = 0x400; bit <= 0x20000; bit <<= 1) {
        include = include || (mask & bit);
        if (include) mask |= bit;
    }
    auto& globals = sdk::GlobalVars::Client();
    if (cacheFrame != globals.framecount) {
        cacheFrame = globals.framecount;
        cachedMask = 0;
        previousMask = requestedMask;
        requestedMask = 0;
    }
    requestedMask |= mask;
    if ((cachedMask & mask) != mask) {
        ReplicatedPlayerLock lock(&bones, player, 0, globals.curtime);
        const int oldMask = cachedMask;
        const int combined = previousMask | mask;
        cachedMask |= combined;
        Vector3 origin = player->vtable->getAbsOrigin(player);
        if (player != sdk::GetLocalPlayer() && g_menuRagebot->IsMasterEnabled() && g_menuRageAimbot->resolver->GetValue())
            origin = GetAbsOrigin();
        auto& layers = GetAnimLayers();
        auto& pose = GetPoseParams();
        auto& eye = GetEyeAngles();
        auto& angles = GetAbsAngles();
        bones.SetupBones(origin, angles, eye, pose, layers, cachedBones.data(), cachedMask);
        if (!(oldMask & 0x200) && (combined & 0x200)) bones.SetupBones_AttachmentHelper(cachedBones.data(), attachments);
    }
    if (output && count > 0 && count <= 256) std::copy_n(cachedBones.begin(), count, output);
}
}
