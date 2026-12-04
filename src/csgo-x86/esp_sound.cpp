#include "esp_sound.hpp"
#include "common_ui.hpp"
#include "esp_overlay.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/soundchannel.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>

namespace aw {
template<> csgo::mod::EspSound* ModuleWithFactory<csgo::mod::EspSound>::CreateModule() {
    return new csgo::mod::impl::EspSound();
}
}
namespace aw::csgo::mod::impl {
EspSound::EspSound() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, -1000, CallbackFlags::Default, &EspSound::OnRender);
}
void EspSound::OnRender(gfx::RenderFrame& frame) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsWorld->sounds->GetValue()) return;
    if (auto* channels = sdk::GetSoundChannels()) {
        for (int i = 0; i < 128; ++i) {
            const auto& channel = channels[i];
            if (std::any_of(items.begin(), items.end(), [&](const auto& marker) { return marker.id == channel.id; })) continue;
            if (channel.entityIndex < 1 || channel.entityIndex > 64) continue;
            auto* engine = sdk::EngineClient::Get();
            if (channel.entityIndex == engine->vtable->getLocalPlayer(engine) || !sdk::PlayerResource::Get()) continue;
            if (channel.sound && channel.sound->GetSoundType() != sdk::SoundFXType::Other) {
                const EspSoundItem item{channel.id, 1, 4, channel.entityIndex, channel.position};
                items.push_back(item);
            }
        }
    }
    auto* local = sdk::GetLocalPlayer();
    for (auto it = items.begin(); it != items.end();) {
        float x, y;
        if (g_espOverlay->WorldToScreen(it->position, &x, &y)) {
            auto* entities = sdk::ClientEntityList::Get();
            auto* entity = entities->vtable->getClientEntity(entities, it->entityIndex);
            gfx::Color color{252,186,3,255};
            if (entity) color = local && local->IsEnemyTo(entity) ? gfx::Color{240,60,30,255} : gfx::Color{30,154,247,255};
            color.a = static_cast<unsigned char>(it->alpha * 255);
            gfx::CanvasCircle circle(frame.context ? &frame.context->GetRenderList() : nullptr);
            circle.SetColor(color);
            circle.Draw3D(it->position, {0,0,1}, it->radius, false, 4);
        }
        const auto dt = sdk::GlobalVars::Client().absoluteframetime;
        if (dt > 0) {
            it->radius += dt * 4;
            it->alpha -= dt;
        }
        if (it->alpha < 0) it = items.erase(it);
        else ++it;
    }
}
}
