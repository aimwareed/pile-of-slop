#include "damageindicator.hpp"
#include "common_modules.hpp"
#include "esp_overlay.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/mathlib.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <fmt/format.h>

namespace aw {
template<> csgo::mod::EspDamageIndicator* ModuleWithFactory<csgo::mod::EspDamageIndicator>::CreateModule() {
    return new csgo::mod::impl::EspDamageIndicator();
}
}
namespace aw::csgo::mod::impl {
EspDamageIndicator::EspDamageIndicator() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspDamageIndicator::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspDamageIndicator::OnGameEvent);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &EspDamageIndicator::OnEspDraw);
}
void EspDamageIndicator::OnInit(CommonInit&) {
    gfx::FontStyle style{64, 600, true, true, true, false};
    font = g_renderResources->CreateFont("Segoe UI Semibold", style);
}
void EspDamageIndicator::OnGameEvent(hk::GameEvent& event) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsWorld->damageIndicator->GetValue() ||
        event.nameHash != 1704416297u) return;

    auto* engine = sdk::EngineClient::Get();
    const int victim = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("userid", 0));
    const int attacker = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("attacker", 0));
    auto* entities = sdk::ClientEntityList::Get();
    auto* entity = entities->vtable->getClientEntity(entities, victim);
    if (!entity || !entity->IsA<sdk::CSPlayer>(true) ||
        entity->networkable.vtable->isDormant(&entity->networkable) ||
        !entity->IsA<sdk::CSPlayer>(true) || attacker != engine->vtable->getLocalPlayer(engine)) return;

    const int damage = event.event->GetInt("dmg_health", 0);
    const float fraction = damage * 0.01f;
    EspDamageIndicatorData item{};
    if (event.event->GetInt("hitgroup", 0) == 1) {
        item.text = "HEADSHOT";
        item.color = {0, 255, 0, 255};
    } else {
        item.text = fmt::format("{}", damage);
        auto green = static_cast<unsigned char>(std::clamp(fraction, 0.0f, 1.0f) * 255);
        item.color = {static_cast<unsigned char>(255 - green), green, 0, 0};
    }
    item.expires = GetRealTime() + 2.0;
    item.position = entity->vtable->getAbsOrigin(entity);
    auto* collision = entity->vtable->getCollideable(entity);
    item.position.z = (collision->vtable->maxs(collision).z + item.position.z) + 8.0f;
    item.targetScale = std::clamp((fraction + 1) * 0.5f, 0.0f, 1.0f);
    item.scale = item.targetScale * 0.25f;
    indicators.push_back(item);
}
void EspDamageIndicator::OnEspDraw(EspDraw& draw) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsWorld->damageIndicator->GetValue()) {
        indicators.clear();
        return;
    }
    auto& list = draw.context->GetRenderList();
    list.BindTexture(nullptr);
    list.ColorModulation() = {1, 1, 1, 1};
    indicators.remove_if([](const EspDamageIndicatorData& item) {
        return GetRealTime() > item.expires || item.alpha <= 0;
    });
    for (auto& item : indicators) {
        const float dt = sdk::GlobalVars::Client().absoluteframetime;
        item.scale = std::min(item.scale + dt * 10, item.targetScale);
        item.verticalOffset -= item.speed * dt;
        item.speed = std::max(item.speed - dt * 20, 0.0f);
        if (item.expires - GetRealTime() <= 1.0)
            item.alpha = std::max(item.alpha - dt * 0.5f, 0.0f);

        const auto& pos = item.position;
        const auto& view = g_espOverlay->GetViewPosition();
        const Vector3 delta{pos.x - view.x, pos.y - view.y, (pos.z + 16) - view.z};
        const float scale = sdk::RemapValClamped(delta.Length(), 0, 2000, 0.1f, 0.5f);
        EulerAngles face{-g_espOverlay->GetViewAngles().pitch, g_espOverlay->GetViewAngles().yaw + 180, 0};
        Vector3 right, up;
        face.Vectors(nullptr, &right, &up);
        gfx::CanvasText text(&list, g_espOverlay->GetFontBig());
        text.SetColor({0, 0, 0, static_cast<unsigned char>(item.alpha * 150)});
        text.SetText(item.text.c_str());
        text.Draw3D({(up.x + right.x) * -0.125f + pos.x, (up.y + right.y) * -0.125f + pos.y,
                     ((up.z + right.z) * -0.125f - item.verticalOffset) + pos.z}, face, scale);
        gfx::Color color = item.color;
        color.a = static_cast<unsigned char>(item.alpha * 255);
        text.SetColor(color);
        text.SetText(item.text.c_str());
        text.Draw3D({pos.x, pos.y, pos.z - item.verticalOffset}, face, scale);
    }
}
}
