#include "esp_extender.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/hud.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/soundchannel.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>
#include <limits>

namespace aw {
template<> csgo::mod::EntityExtender* ModuleWithFactory<csgo::mod::EntityExtender>::CreateModule() {
    return new csgo::mod::impl::EntityExtender();
}
}
namespace aw::csgo::mod {
EntityExtender* g_entityExtender;
namespace impl {
struct EntityExtender::Radar {
    struct Entry {
        Vector3 origin;
        std::byte fields12[360];
    };
    std::byte fields0[332];
    Entry players[65];
    std::byte fields24512[45232];
    uint32_t spotted[3];
};
EntityExtender::EntityExtender() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 0, CallbackFlags::Default, &EntityExtender::OnGameEvent);
    static_assert(offsetof(Radar, spotted) == 69744);
}
EntityTracker* EntityExtender::GetEntityTrack(int index) {
    return static_cast<unsigned>(index) < tracks.size() ? &tracks[index] : nullptr;
}
EntityTracker* EntityExtender::GetEntityTrack(sdk::BaseEntity* entity) {
    return GetEntityTrack(entity->networkable.vtable->entityIndex(&entity->networkable));
}
float EntityExtender::GetCurrentTime() { return currentTime; }
float EntityExtender::GetDormantTime(sdk::BaseEntity* entity) {
    auto* track = GetEntityTrack(entity);
    return track ? currentTime - std::max(track->lastActive, track->lastUpdate) : std::numeric_limits<float>::max();
}
void EntityExtender::OnActive(sdk::BaseEntity* entity) {
    auto* track = GetEntityTrack(entity);
    if (!track) return;
    track->lastActive = currentTime;
    track->origin = entity->vtable->getAbsOrigin(entity);
    track->weaponID = -1;
    if (entity->IsA<sdk::CSPlayer>(true)) {
        auto* weapon = entity->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        if (weapon) track->weaponID = weapon->Property<unsigned short>(sdk::EconEntity::__prop_GetItemDefinitionIndex);
    }
}
bool EntityExtender::OnDormant(sdk::BaseEntity* entity) {
    const int index = entity->networkable.vtable->entityIndex(&entity->networkable);
    auto* track = GetEntityTrack(index);
    if (!track) return false;
    auto* resource = sdk::PlayerResource::Get();
    if (!resource) return false;
    if (radar && (radar->spotted[index >> 5] & (1u << (index & 31)))) {
        track->lastActive = currentTime;
        track->origin = radar->players[index].origin;
    }
    if (!resource->Property<bool>(sdk::PlayerResource::__prop_IsAlive + index)) *track = {};
    if (GetDormantTime(entity) >= 2) return false;
    sdk::BaseEntity::m_SetAbsOrigin(entity, track->origin);
    if (entity->IsA<sdk::CSPlayer>(true)) {
        entity->Property<int>(sdk::BasePlayer::__prop_GetHealth) = resource->Property<int>(sdk::PlayerResource::__prop_GetHealth + 4 * index);
        entity->Property<int>(sdk::CSPlayer::__prop_ArmorValue) = resource->Property<int>(sdk::CSPlayerResource::__prop_GetArmor + 4 * index);
    }
    return true;
}
void EntityExtender::OnGameEvent(hk::GameEvent& event) {
    if (event.nameHash == 0xd8d4d860) {
        auto* engine = sdk::EngineClient::Get();
        int index = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("userid", 0));
        if (auto* track = GetEntityTrack(index)) track->weaponID = event.event->GetInt("defindex", 0);
    } else if (event.nameHash == 0xbd58f896 || event.nameHash == 0x490a4176) {
        tracks.fill({});
    }
}
void EntityExtender::Update(float time) {
    currentTime = time;
    if (auto* channels = sdk::GetSoundChannels()) {
        for (unsigned i = 0; i < soundIDs.size(); ++i) {
            if (soundIDs[i] != channels[i].id) {
                soundIDs[i] = channels[i].id;
                soundTimes[i] = time;
            }
        }
    }
    if (auto* channels = sdk::GetSoundChannels()) {
        for (unsigned i = 0; i < soundTimes.size(); ++i) {
            const auto& channel = channels[i];
            if (channel.entityIndex < 1 || channel.entityIndex > 64) continue;
            auto* engine = sdk::EngineClient::Get();
            if (channel.entityIndex == engine->vtable->getLocalPlayer(engine)) continue;
            if (channel.position.x == 0 && channel.position.y == 0 && channel.position.z == 0) continue;
            auto* track = GetEntityTrack(channel.entityIndex);
            if (track && soundTimes[i] > track->lastActive) {
                track->lastActive = time;
                track->origin = channel.position;
                if (channel.sound && channel.sound->GetSoundType() == sdk::SoundFXType::Weapons) track->origin.z -= 48;
            }
        }
    }
    auto* hud = sdk::FindHudElement("CCSGO_HudRadar");
    radar = hud ? reinterpret_cast<Radar*>(reinterpret_cast<std::byte*>(hud) - 20) : nullptr;
}
}
}
