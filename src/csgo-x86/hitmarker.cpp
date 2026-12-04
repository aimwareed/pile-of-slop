#include "hitmarker.hpp"
#include "common_modules.hpp"
#include "csgo_mod_visuals_rsrc_data.hpp"
#include "esp_overlay.hpp"
#include "shotlog.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <limits>

namespace aw {
template<> csgo::mod::Hitmarker* ModuleWithFactory<csgo::mod::Hitmarker>::CreateModule() {
    return new csgo::mod::impl::Hitmarker();
}
}
namespace aw::csgo::mod::impl {
Hitmarker::Hitmarker() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Hitmarker::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Hitmarker::OnRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Hitmarker::OnGameEvent);
}
void Hitmarker::OnInit(CommonInit&) {
    texture = g_renderResources->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_hitmarker_png, 3);
}
void Hitmarker::OnGameEvent(hk::GameEvent& event) {
    if (!g_menuVisuals->IsMasterEnabled() || (!g_menuVisualsWorld->hitMarker->GetValue() &&
        !g_menuVisualsWorld->hitSound->GetValue()) || event.nameHash != 1704416297u) return;
    auto* engine = sdk::EngineClient::Get();
    const int attacker = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("attacker", 0));
    if (attacker != engine->vtable->getLocalPlayer(engine)) return;
    const int victim = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("userid", 0));
    auto* list = sdk::ClientEntityList::Get();
    auto* entity = list->vtable->getClientEntity(list, victim);
    if (entity && entity->IsA<sdk::CSPlayer>(true)) Add(static_cast<sdk::CSPlayer*>(entity));
}
void Hitmarker::Add(sdk::CSPlayer* player) {
    Vector3 position = player->GetWorldSpaceCenter();
    if (auto* shot = g_shotAnalysis->GetLastShot(true)) {
        const Vector3 origin = player->vtable->getAbsOrigin(player);
        float nearest = std::numeric_limits<float>::max();
        const auto& impacts = shot->impacts;
        for (unsigned int i = 0; i < std::min(impacts.count, 8u); ++i) {
            const auto& point = impacts.entries[(impacts.count - 1 - i) & 7];
            const Vector3 offset{origin.x - point.x, origin.y - point.y, origin.z - point.z};
            const float distance = offset.LengthSqr();
            if (distance < nearest) {
                nearest = distance;
                position = point;
            }
        }
    }
    markers[count++ % markers.size()] = {2.0f, position};
    if (g_menuVisualsWorld->hitSound->GetValue()) {
        auto* engine = sdk::EngineClient::Get();
        engine->vtable->clientCmdUnrestricted(engine, "play buttons\\arena_switch_press_02.wav", false);
    }
}
void Hitmarker::OnRender(gfx::RenderFrame& frame) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsWorld->hitMarker->GetValue()) return;
    for (auto& marker : markers) {
        if (!(marker.remaining > 0)) continue;
        float x, y;
        if (g_espOverlay->WorldToScreen(marker.position, &x, &y)) {
            const float halfWidth = static_cast<float>(texture->GetWidth() >> 1);
            const float halfHeight = static_cast<float>(texture->GetHeight() >> 1);
            gfx::CanvasRect rect(frame.context ? &frame.context->GetRenderList() : nullptr, texture.Get());
            rect.SetColor({255, 255, 255, static_cast<unsigned char>(marker.remaining * 127.5f)});
            rect.DrawFilled(x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
        }
        const float elapsed = sdk::GlobalVars::Client().absoluteframetime;
        if (elapsed > 0) marker.remaining -= elapsed;
    }
}
}
