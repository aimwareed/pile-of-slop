#include "crosshair.hpp"
#include "common_ui.hpp"
#include "csgo_mod_visuals_rsrc_data.hpp"
#include "tracehitchance.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cmath>

namespace aw {
template<> csgo::mod::Crosshair* ModuleWithFactory<csgo::mod::Crosshair>::CreateModule() {
    return new csgo::mod::impl::Crosshair();
}
}
namespace aw::csgo::mod::impl {
Crosshair::Crosshair() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Crosshair::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Crosshair::OnShutdown);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Crosshair::OnRender);
    renderer = GetModuleMgr()->FindOrCreateModule<gfx::RenderSystem>();
}
void Crosshair::OnInit(CommonInit&) {
    texture = renderer->GetResources()->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_crosshair_png, 3);
    sdk::crosshair->SetValue(sdk::crosshair->GetDefaultValue());
}
void Crosshair::OnShutdown(CommonShutdown&) {
    sdk::crosshair->SetValue(sdk::crosshair->GetDefaultValue());
}
void Crosshair::OnRender(gfx::RenderFrame& frame) {
    bool enabled = false;
    if (g_menuVisuals->IsMasterActive()) {
        auto* engine = sdk::EngineClient::Get();
        enabled = engine->vtable->isInGame(engine) && g_menuVisualsOther->crosshair->GetValue();
    }
    if (enabled != active) {
        active = enabled;
        sdk::crosshair->SetValue(static_cast<int>(!active));
    }
    if (active) {
        auto* context = frame.context;
        const float x = context->GetScreenWidth() * 0.5f;
        const float y = context->GetScreenHeight() * 0.5f;
        const float radius = context->GetScreenHeight() * 0.0125f;
        gfx::CanvasRect rect(&context->GetRenderList(), texture.Get());
        rect.SetColor(g_menuVisualsOther->crosshairColor->GetValue());
        rect.DrawFilled(x - radius, y - radius, x + radius, y + radius);
    }
    DrawRecoilCrosshair(frame);
}
void Crosshair::DrawRecoilCrosshair(gfx::RenderFrame& frame) {
    if (!g_menuVisuals->IsMasterEnabled()) return;
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isInGame(engine)) return;
    const int mode = g_menuVisualsOther->recoilCrosshair->GetValue();
    if (!mode) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) return;
    auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (!entity) return;
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    const auto* data = weapon->GetCSWpnData();
    if (!data || data->type < 1 || data->type > 6) return;

    const int fov = player->Property<int>(sdk::BasePlayer::__prop_GetFOV);
    const float inverseFov = 1.0f / (fov ? fov : 90);
    const float width = frame.context->GetScreenWidth();
    const float height = frame.context->GetScreenHeight();
    auto punch = player->Property<EulerAngles>(sdk::BasePlayer::__prop_GetAimPunchAngle);
    const float recoil = sdk::weapon_recoil_scale->SilentGetFloat();
    punch.pitch *= recoil;
    punch.yaw *= recoil;
    if (!g_menuVisualsOther->noRecoil->GetValue()) {
        punch.pitch *= 0.5f;
        punch.yaw *= 0.5f;
    }
    if (g_menuRagebot->IsMasterEnabled() && g_menuRageAimbot->antiRecoil->GetValue()) punch.Clear();
    const float x = (width + 1) * 0.5f - (inverseFov * punch.yaw) * width;
    const float y = (inverseFov * punch.pitch) * height + height * 0.5f + 0.5f;
    const float inaccuracy = weapon->GetInaccuracy();
    const auto radius = [&](float spread) { return (RadToDeg(std::atan(spread)) * inverseFov) * height; };
    const float spreadRadius = radius(weapon->GetSpread(false) + inaccuracy);
    const auto color = g_menuVisualsOther->recoilColor->GetValue();
    gfx::CanvasCircle circle(&frame.context->GetRenderList());
    if (mode == 1) {
        circle.SetColor(color);
        circle.Draw(x, y, spreadRadius, false, 4);
    } else if (mode == 2) {
        circle.DrawFade(x, y, spreadRadius, {0,0,0,0}, color, 4);
    } else if (mode == 3 && g_ragebot->IsActive(nullptr)) {
        circle.SetColor(color);
        auto* chance = g_ragebot->GetHitChance();
        circle.Draw(x, y, radius(chance->GetSpreadAtDistance(1)), false, 4);
        circle.Draw(x, y, radius(chance->GetSpreadMaxAtDistance(1)), false, 4);
    }
}
}
