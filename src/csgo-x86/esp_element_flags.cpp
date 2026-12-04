#include "esp_elements.hpp"
#include "replicated_record.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include <cmath>

namespace aw::csgo::mod {
void EspElementFlags::Render(EspBuilder& builder) {
    bool c4 = false, defuse = false, plant = false, scope = false, flash = false;
    bool reload = false, kit = false, duck = false;
    float lagAlpha = 0, tickAlpha = 0;
    auto* entity = builder.GetBaseEntity();
    if (!entity) {
        c4 = hasC4.check->GetValue();
        defuse = defusing.check->GetValue();
        plant = planting.check->GetValue();
        scope = scoped.check->GetValue();
        flash = flashed.check->GetValue();
        reload = reloading.check->GetValue();
        kit = hasDefuser.check->GetValue();
        duck = fakeDucking.check->GetValue();
        lagAlpha = lagComp.check->GetValue() ? 1.0f : 0.0f;
        tickAlpha = tickBase.check->GetValue() ? 1.0f : 0.0f;
    } else if (entity->IsA<sdk::CSPlayer>(true)) {
        auto* player = static_cast<sdk::CSPlayer*>(entity);
        if (hasC4.check->GetValue()) {
            if (auto* resource = static_cast<sdk::CSPlayerResource*>(sdk::PlayerResource::Get())) {
                auto* network = entity->vtable->getNetworkable(entity);
                c4 = resource->PlayerC4() == network->vtable->entityIndex(network);
            }
        }
        if (!player->networkable.vtable->isDormant(&player->networkable)) {
            auto activeLayer = [&](int layer, int activity) {
                auto* overlay = player->GetAnimLayer(layer);
                return overlay && overlay->weight != 0 && static_cast<int>(player->GetLayerActivity(layer)) == activity;
            };
            defuse = defusing.check->GetValue() && player->Property<bool>(sdk::CSPlayer::__prop_IsDefusing);
            plant = planting.check->GetValue() && activeLayer(8, 978);
            scope = scoped.check->GetValue() && player->Property<bool>(sdk::CSPlayer::__prop_IsScoped);
            if (flashed.check->GetValue()) {
                auto* layer = player->GetAnimLayer(9);
                flash = layer && layer->weight > 0.5f;
            }
            reload = reloading.check->GetValue() && activeLayer(1, 967);
            kit = hasDefuser.check->GetValue() && player->Property<bool>(sdk::CSPlayer::__prop_HasDefuser);
            if (auto* enemy = g_replicatedState->GetEnemyPlayer(player)) {
                auto& history = enemy->history;
                const float interval = sdk::GlobalVars::Client().interval_per_tick;
                const float now = sdk::GetClientState()->serverTick * interval;
                if (fakeDucking.check->GetValue()) {
                    const float amount = player->Property<float>(sdk::BasePlayer::__prop_GetDuckAmount);
                    duck = amount > 0.01f && amount <= 0.9f && player->Property<float>(sdk::BasePlayer::__prop_GetDuckSpeed) == 8 &&
                           !(player->Property<int>(sdk::BasePlayer::__prop_GetFlags) & 2);
                }
                if (lagComp.check->GetValue()) {
                    auto* previous = history.Newest();
                    for (unsigned i = 0; i < history.Size(); ++i) {
                        auto& record = history.FromNewest(i);
                        float age = now - record.simulationTime;
                        if (age > 0.5f) break;
                        if (!history.IsIterationValid(previous, &record)) {
                            lagAlpha = 1.0f - 4.0f * std::clamp(age - 0.25f, 0.0f, 0.25f);
                            break;
                        }
                        previous = &record;
                    }
                }
                if (tickBase.check->GetValue()) {
                    const int limit = g_serverState->GetClockCorrectionTicks();
                    for (unsigned i = 0; i < history.Size(); ++i) {
                        const auto& record = history.FromNewest(i);
                        const float ticks = std::fabs(record.serverTime - record.simulationTime) * (1.0f / interval);
                        if (static_cast<int>(ticks + 0.5f) > limit) {
                            tickAlpha = 1.0f - 4.0f * std::clamp(now - record.serverTime, 0.0f, 0.25f);
                            break;
                        }
                    }
                }
            }
        }
    }
    const auto position = GetAnchor();
    auto draw = [&](const char* text, const Option& option, float alpha = -1) {
        auto color = option.color->GetValue();
        if (alpha >= 0) color.a = static_cast<unsigned char>(alpha * 255);
        builder.DrawText(text, position, color, cheat::EspFont::Small);
    };
    if (c4) draw("C4", hasC4);
    if (defuse) draw("DEFUSE", defusing);
    if (plant) draw("PLANT", planting);
    if (scope) draw("SCOPE", scoped);
    if (flash) draw("FLASH", flashed);
    if (reload) draw("RELOAD", reloading);
    if (kit) draw("KIT", hasDefuser);
    if (duck) draw("FD", fakeDucking);
    if (lagAlpha > 0) draw("LC", lagComp, lagAlpha);
    if (tickAlpha > 0) draw("TB", tickBase, tickAlpha);
}
}
