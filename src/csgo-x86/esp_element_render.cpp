#include "esp_entity_base.hpp"
#include "dangerzoneutils.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod {
extern ui::VisualsEspBuilder* g_menuVisualsEsp;
constexpr gfx::Color white{255, 255, 255, 255};

void EspElementDormant::Render(EspBuilder&) {}
void EspElementDefuser::Render(EspBuilder&) {}
void EspElementDangerZone::Render(EspBuilder&) {}

void EspElementBox::Render(EspBuilder& builder) {
    if (owner == g_menuVisualsEsp->GetEntityWeapon() && mode->GetValue() == 0) return;
    auto* entity = builder.GetBaseEntity();
    if (entity && entity->IsA<sdk::BaseCSGrenadeProjectile>(true)) return;
    builder.SetBoxColor(owner->GetBoxColor(entity));
    builder.DrawBox(mode->GetValue() == 1);
}
void EspElementNamePlayer::Render(EspBuilder& builder) {
    auto* entity = builder.GetBaseEntity();
    if (!entity) {
        builder.DrawText("Larry", GetAnchor(), GetColor());
        return;
    }
    if (!entity->IsA<sdk::CSPlayer>(true)) return;
    auto* engine = sdk::EngineClient::Get();
    sdk::PlayerInfo info;
    int index = entity->networkable.vtable->entityIndex(&entity->networkable);
    if (engine->vtable->getPlayerInfo(engine, index, &info)) builder.DrawText(info.name, GetAnchor(), GetColor());
}
void EspElementArmor::Render(EspBuilder& builder) {
    auto* entity = builder.GetBaseEntity();
    if (!entity) {
        builder.DrawText("HK", GetAnchor(), GetColor(), cheat::EspFont::Small);
        return;
    }
    if (!entity->IsA<sdk::CSPlayer>(true)) return;
    char label[3]{};
    char* end = label;
    if (entity->Property<bool>(sdk::CSPlayer::__prop_HasHelmet)) *end++ = 'H';
    if (entity->Property<int>(sdk::CSPlayer::__prop_ArmorValue) > 0) *end++ = 'K';
    if (end != label) builder.DrawText(label, GetAnchor(), GetColor(), cheat::EspFont::Small);
}
void EspElementMoney::Render(EspBuilder& builder) {
    int account = 16000;
    if (auto* entity = builder.GetBaseEntity()) {
        if (entity->networkable.vtable->isDormant(&entity->networkable) || !entity->IsA<sdk::CSPlayer>(true)) return;
        account = entity->Property<int>(sdk::CSPlayer::__prop_GetAccount);
        if (account == -1) return;
    }
    auto label = "$" + std::to_string(account);
    builder.DrawText(label.c_str(), GetAnchor(), GetColor(), cheat::EspFont::Small);
}
void EspElementPing::Render(EspBuilder& builder) {
    int ping;
    if (auto* entity = builder.GetBaseEntity()) {
        auto* resource = sdk::PlayerResource::Get();
        if (!resource) return;
        auto index = entity->networkable.vtable->entityIndex(&entity->networkable);
        ping = resource->Ping(index);
    } else {
        ping = static_cast<int>(std::sin(builder.GetExtra()) * 5.0 + 20.0);
    }
    if (ping == -1) return;
    auto label = std::to_string(ping) + "ms";
    builder.DrawText(label.c_str(), GetAnchor(), GetColor(), cheat::EspFont::Small);
}
void EspElementHealth::Render(EspBuilder& builder) {
    int health = 100;
    if (auto* entity = builder.GetBaseEntity()) {
        if (entity->IsA<sdk::CSPlayer>(true)) health = entity->Property<int>(sdk::BasePlayer::__prop_GetHealth);
    } else {
        float phase = static_cast<float>(builder.GetExtra() * 1.5707963705062866);
        health = static_cast<int>((std::sin(phase) + 1.0f) * 50.0f);
    }
    if (bar->GetValue()) {
        builder.DrawBar(std::clamp(health * 0.01f, 0.0f, 1.0f), number->GetValue() && health != 100 ? health : -1,
                        GetAnchor(), fullColor->GetValue(), emptyColor->GetValue());
    } else if (number->GetValue()) {
        builder.DrawText(std::to_string(health).c_str(), GetAnchor(), white);
    }
}
void EspElementAmmo::Render(EspBuilder& builder) {
    float fraction;
    if (auto* entity = builder.GetBaseEntity()) {
        if (entity->networkable.vtable->isDormant(&entity->networkable)) return;
        auto* weapon = entity;
        sdk::AnimationLayer* reload = nullptr;
        if (entity->IsA<sdk::CSPlayer>(true)) {
            weapon = entity->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
            if (!weapon || weapon->Property<int>(sdk::BaseCombatWeapon::__prop_GetClip1) < 0) return;
            auto* player = static_cast<sdk::BaseAnimating*>(entity);
            if (static_cast<int>(player->GetLayerActivity(1)) == 967) {
                auto* layer = player->GetAnimLayer(1);
                if (layer->weight != 0.0f) reload = layer;
            }
        } else if (!weapon->IsA<sdk::WeaponCSBase>(true)) return;
        if (reload) {
            fraction = reload->cycle;
        } else {
            int clip = weapon->Property<int>(sdk::BaseCombatWeapon::__prop_GetClip1);
            if (clip < 0) return;
            auto* data = reinterpret_cast<sdk::WeaponCSBase*>(weapon)->GetCSWpnData();
            if (data->maxClip1 <= 0) return;
            fraction = static_cast<float>(clip) / static_cast<float>(data->maxClip1);
        }
    } else {
        float phase = static_cast<float>(builder.GetExtra() * 1.5707963705062866);
        fraction = (std::sin(phase) + 1.0f) * 0.5f;
    }
    if (fraction != -1.0f)
        builder.DrawBar(std::clamp(fraction, 0.0f, 1.0f), -1, GetAnchor(), GetColor(), colors[1]->GetValue());
}
void EspElementNameWeapon::Render(EspBuilder& builder) {
    auto* entity = builder.GetBaseEntity();
    if (!entity) {
        DrawWeapon(builder, 7, GetAnchor(), mode->GetValue() == 1, GetColor(), false);
    } else if (entity->IsA<sdk::WeaponCSBase>(true) || entity->IsBaseClass(sdk::EconEntity::__table_DT_EconEntity, false)) {
        auto item = entity->Property<std::uint16_t>(sdk::EconEntity::__prop_GetItemDefinitionIndex);
        DrawWeapon(builder, item, GetAnchor(), mode->GetValue() == 1, GetColor(), false);
    } else if (DangerZoneUtils::IsItem(entity) || DangerZoneUtils::IsTurret(entity)) {
        builder.DrawText(DangerZoneUtils::GetName(entity).data(), GetAnchor(), GetColor());
    }
}
void EspElementWeapon::Render(EspBuilder& builder) {
    bool icon = mode->GetValue() == 1;
    auto* player = builder.GetBaseEntity();
    if (!player) {
        bool friendly = owner == g_menuVisualsEsp->GetEntityFriendly();
        if (active->GetValue()) DrawWeapon(builder, friendly ? 60 : 7, GetAnchor(), icon, GetColor(), false);
        if (inventory->GetValue()) {
            DrawWeapon(builder, 42, GetAnchor(), icon, white, false);
            DrawWeapon(builder, friendly ? 32 : 4, GetAnchor(), icon, white, false);
        }
        if (nades->GetValue()) DrawWeapon(builder, 44, GetAnchor(), icon, white, false);
        return;
    }
    if (!player->IsA<sdk::CSPlayer>(true)) return;
    auto* held = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (active->GetValue() && held) {
        auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(held);
        auto item = weapon->GetItemDefinitionIndex();
        bool alternate = item == 44 || item == 46 || item == 48 || item == 31 || weapon->GetCSWpnData()->type == 0;
        DrawWeapon(builder, item, GetAnchor(), icon, colors[alternate]->GetValue(), false);
    }
    if (!inventory->GetValue() && !nades->GetValue()) return;
    auto& weapons = player->Property<sdk::BaseHandle[64]>(sdk::BaseCombatCharacter::__prop_GetMyWeapons);
    for (const auto& handle : weapons) {
        auto* entity = handle.Get();
        if (!entity || entity == held || !entity->IsA<sdk::WeaponCSBase>(true)) continue;
        auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
        if (weapon->GetCSWpnData()->type == 9 ? nades->GetValue() : inventory->GetValue())
            DrawWeapon(builder, weapon->GetItemDefinitionIndex(), GetAnchor(), icon, white, false);
    }
}

void EspElementNades::AddDecoyToTracker(int index, float time) { decoyTimes[index] = time; }
void EspElementNades::UpdateDecoyTracker() {
    auto& globals = sdk::GlobalVars::Client();
    float now = globals.tickcount * globals.interval_per_tick;
    std::erase_if(decoyTimes, [now](const auto& entry) { return std::abs(entry.second - now) > 30.0f; });
}
void EspElementC4Timer::Render(EspBuilder& builder) {
    auto* entity = builder.GetBaseEntity();
    if (!entity || entity->networkable.vtable->isDormant(&entity->networkable) ||
        !entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, true)) return;
    auto rect = builder.GetBox();
    DrawC4Timer(builder, reinterpret_cast<sdk::PlantedC4*>(entity), (rect[0] + rect[2]) * 0.5f, (rect[1] + rect[3]) * 0.5f);
}
}
