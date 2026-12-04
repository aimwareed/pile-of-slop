#include "effectremoval.hpp"
#include "common_ui.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/clientclass.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/studiorender.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cstring>

namespace aw {
template<> csgo::mod::EffectRemoval* ModuleWithFactory<csgo::mod::EffectRemoval>::CreateModule() {
    return new csgo::mod::impl::EffectRemoval();
}
}

namespace aw::csgo::mod::impl {
namespace {
sdk::BaseEntity* activeWeapon(sdk::CSPlayer* player) {
    return player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
}

// The callbacks distinguish engine drawing sites by the first four bytes at the return address.
unsigned int callerWord(const void* address) {
    unsigned int bytes;
    std::memcpy(&bytes, address, sizeof(bytes));
    return bytes;
}
}

EffectRemoval::EffectRemoval() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    auto listen = [&](int priority, auto method) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, method);
    };
    listen(-1, &EffectRemoval::OnInPrediction);
    listen(-1, &EffectRemoval::OnFlashDuration);
    listen(-1, &EffectRemoval::OnShouldDrawFog);
    listen(-1, &EffectRemoval::OnDrawWorldLists);
    listen(-1, &EffectRemoval::OnPaintTraverse);
    listen(-1, &EffectRemoval::OnDrawSetColor);
    listen(-1, &EffectRemoval::OnSmokeEffectTickBegin);
    listen(0, &EffectRemoval::OnRenderFrame);
    listen(2, &EffectRemoval::OnCalcView);
    listen(-1, &EffectRemoval::OnRenderStartPre);
    listen(1, &EffectRemoval::OnRenderStartPost);
    listen(1, &EffectRemoval::OnRenderViewPost);
    listen(1, &EffectRemoval::OnGetViewModelFOV);
}

bool EffectRemoval::IsScopeRemoval() {
    return g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noScope->GetValue();
}

void EffectRemoval::OnCalcView(hk::PlayerCalcView& event) {
    auto* player = sdk::GetLocalPlayer();
    if (player && player->IsAlive() && (IsScopeRemoval() || !player->Property<bool>(sdk::CSPlayer::__prop_IsScoped)))
        *event.fov = g_menuVisualsWorld->fov->GetValue();
}

void EffectRemoval::OnGetViewModelFOV(hk::GetViewModelFOV& event) {
    if (g_menuVisualsWorld->viewmodelFov->GetValue() != 54.0f)
        event.fov = g_menuVisualsWorld->viewmodelFov->GetValue();
}

void EffectRemoval::OnRenderStartPre(hk::OnRenderStart&) {
    savedFov = savedZoomLevel = 0;
    savedScoped = false;
    auto* player = sdk::GetLocalPlayer();
    if (!player) return;
    auto& fov = player->Property<int>(sdk::BasePlayer::__prop_GetFOV);
    auto& scoped = player->Property<bool>(sdk::CSPlayer::__prop_IsScoped);
    savedFov = fov;
    savedScoped = scoped;
    if (IsScopeRemoval()) {
        fov = player->Property<int>(sdk::BasePlayer::__prop_GetDefaultFOV);
        scoped = false;
    }
    auto* weapon = activeWeapon(player);
    if (weapon && weapon->IsA<sdk::WeaponCSBaseGun>(true)) {
        auto& zoom = weapon->Property<int>(sdk::WeaponCSBaseGun::__prop_GetZoomLevel);
        savedZoomLevel = zoom;
        if (IsScopeRemoval()) zoom = 0;
    }
}

void EffectRemoval::OnRenderStartPost(hk::OnRenderStart&) {
    auto* player = sdk::GetLocalPlayer();
    if (!player) return;
    if (savedFov) player->Property<int>(sdk::BasePlayer::__prop_GetFOV) = savedFov;
    auto* weapon = activeWeapon(player);
    if (weapon && weapon->IsA<sdk::WeaponCSBaseGun>(true))
        weapon->Property<int>(sdk::WeaponCSBaseGun::__prop_GetZoomLevel) = savedZoomLevel;
}

void EffectRemoval::OnRenderViewPost(hk::RenderView&) {
    if (auto* player = sdk::GetLocalPlayer()) player->Property<bool>(sdk::CSPlayer::__prop_IsScoped) = savedScoped;
}

void EffectRemoval::OnDrawSetColor(hk::DrawSetColor& event) {
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noScopeDirt->GetValue() &&
        callerWord(event.caller) == 539249803u) event.alpha = 0;
}

void EffectRemoval::OnPaintTraverse(hk::PaintTraverse& event) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsOther->noScopeOverlay->GetValue() ||
        callerWord(event.caller) != 1206930827u) return;
    const char* name = event.panel->vtable->getName(event.panel, event.id);
    if (name[0] == 'H' && name[3] == 'Z') event.callOriginal = false;
}

void EffectRemoval::OnRenderFrame(gfx::RenderFrame& frame) {
    auto* player = sdk::GetLocalPlayer();
    if (player && g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noScopeOverlay->GetValue()) {
        auto* weapon = activeWeapon(player);
        const int item = weapon ? reinterpret_cast<sdk::EconEntity*>(weapon)->GetItemDefinitionIndex() : -1;
        if (player->Property<bool>(sdk::CSPlayer::__prop_IsScoped) && item != 8 && item != 39) {
            const float width = static_cast<float>(frame.context->GetScreenWidth());
            const float height = static_cast<float>(frame.context->GetScreenHeight());
            gfx::CanvasLine line(&frame.context->GetRenderList());
            line.SetColor({0, 0, 0, 255});
            line.Draw(0.0f, height * 0.5f, width, height * 0.5f + 1.0f);
            line.Draw(width * 0.5f, 0.0f, width * 0.5f + 1.0f, height);
        }
    }
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noSmoke->GetValue()) *sdk::g_smokeGrenades = 0;
}

void EffectRemoval::OnDrawWorldLists(hk::DrawWorldLists&) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsOther->noFog->GetValue()) return;
    auto* materials = sdk::MaterialSystem::Get();
    if (auto* context = materials->vtable->getRenderContext(materials)) {
        context->vtable->beginRender(context);
        context->vtable->fogMode(context, 0);
        context->vtable->endRender(context);
    }
}

void EffectRemoval::OnShouldDrawFog(hk::ShouldDrawFog& event) {
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noFog->GetValue()) {
        event.callOriginal = false;
        event.result = false;
    }
}

void EffectRemoval::OnFlashDuration(hk::FlashDuration& event) {
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noFlash->GetValue()) {
        *event.output = 0.0f;
        event.callOriginal = false;
    }
}

void EffectRemoval::OnSmokeEffectTickBegin(hk::SmokeEffectTickBegin& event) {
    if (g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->noSmoke->GetValue())
        event.projectile->Property<bool>(event.data->prop->offset + 12) = true;
}

void EffectRemoval::OnInPrediction(hk::InPrediction& event) {
    if (!g_menuVisuals->IsMasterEnabled() || !g_menuVisualsOther->noRecoil->GetValue() ||
        callerWord(event.callerStack[3]) != 141934724u) return;
    const float scale = sdk::weapon_recoil_scale->SilentGetFloat();
    const auto aim = event.player->Property<EulerAngles>(sdk::BasePlayer::__prop_GetAimPunchAngle);
    const float tracking = sdk::view_recoil_tracking->SilentGetFloat();
    const auto& view = event.player->Property<EulerAngles>(sdk::BasePlayer::__prop_GetViewPunchAngle);
    event.angles->pitch -= aim.pitch * scale * tracking + view.pitch;
    event.angles->yaw -= aim.yaw * scale * tracking + view.yaw;
    event.angles->roll -= aim.roll * scale * tracking + view.roll;
}
}
