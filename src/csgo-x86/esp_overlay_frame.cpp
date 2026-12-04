#include "esp_overlay.hpp"
#include "common_modules.hpp"
#include "csgo_mod_visuals_rsrc_data.hpp"
#include "esp_entity_base.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-lua-x86/lib_callbacks.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/view_events.hpp"
#include "../csgo-lua-x86/cls_espbuilder.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include "../csgo-sdk-x86/viewmodel.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cmath>
#include <limits>

namespace aw {
template<> cheat::EspBase* ModuleWithFactory<cheat::EspBase>::CreateModule() {
    return new csgo::mod::impl::EspOverlay();
}

template<> csgo::mod::EspOverlay* ModuleMgr::CreateModule<csgo::mod::EspOverlay>() {
    return static_cast<csgo::mod::EspOverlay*>(ModuleWithFactory<cheat::EspBase>::CreateModule());
}
}
namespace aw::csgo::mod {
EspOverlay* g_espOverlay;
namespace impl {
EspOverlay::EspOverlay() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -100000, CallbackFlags::Default, &EspOverlay::OnPreRender);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &EspOverlay::OnRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspOverlay::OnEspDraw);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &EspOverlay::OnPostViewDrawScene);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspOverlay::OnGameEvent);
}
void EspOverlay::OnInit(CommonInit& event) {
    cheat::EspBase::OnInit(event);
    arrow = g_renderSystem->GetResources()->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_arrow_png, 4);
}
void EspOverlay::OnGameEvent(hk::GameEvent& event) {
    if (event.nameHash != 0x61e99fd6) return;
    auto& globals = sdk::GlobalVars::Client();
    g_menuVisualsEsp->GetEntityWeapon()->nades->AddDecoyToTracker(event.event->GetInt("entityid", 0), globals.tickcount * globals.interval_per_tick);
}
void EspOverlay::OnPostViewDrawScene(hk::PostViewDrawScene& event) {
    auto frame = sdk::GlobalVars::Client().framecount;
    if (lastViewFrame == frame) return;
    lastViewFrame = frame;
    using ComputeViewMatrices = void (__thiscall *)(sdk::ViewSetup*, Matrix4*, Matrix4*, Matrix4*);
    static auto compute = reinterpret_cast<ComputeViewMatrices>(FindPattern(sdk::enginedll.textStart, sdk::enginedll.textSize, 0x6e72151b, 0x7f0ffedf, true));
    Matrix4 view, projection;
    compute(event.view, &view, &projection, &worldToClip);
    viewTransposed = view.Transpose();
    projectionTransposed = projection.Transpose();
    viewPosition = event.view->origin;
    viewAngles = event.view->angles;
    viewForward = viewAngles.Forward();
    width = static_cast<float>(event.view->width);
    height = static_cast<float>(event.view->height);
}

void EspOverlay::OnRender(gfx::RenderFrame&) { NoRenderingThink(); }
void EspOverlay::NoRenderingThink() {
    static int lastUpdate;
    const auto tick = sdk::GlobalVars::Client().tickcount;
    if (lastUpdate == tick) return;
    lastUpdate = tick;
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    auto* list = sdk::ClientEntityList::Get();
    for (int i = 1; i <= list->vtable->getHighestEntityIndex(list); ++i) {
        auto* entity = list->vtable->getClientEntity(list, i);
        if (!entity) continue;
        auto& mode = entity->Property<unsigned char>(sdk::BaseEntity::__prop_GetRenderMode);
        unsigned char wanted = mode;
        auto& config = *g_menuVisualsOther;
        if (entity->IsA<sdk::CSPlayer>(true)) {
            const bool hide = local->IsEnemyTo(entity) ? config.noEnemies->GetValue() : config.noTeammates->GetValue() && entity != local;
            wanted = g_menuVisuals->IsMasterEnabled() && hide ? 10 : 0;
        } else if (entity->IsA<sdk::WeaponCSBase>(true)) {
            wanted = g_menuVisuals->IsMasterEnabled() && config.noWeapons->GetValue() ? 10 : 0;
        } else if (entity->IsBaseClass(sdk::CSRagdoll::__table_DT_CSRagdoll, false)) {
            wanted = g_menuVisuals->IsMasterEnabled() && config.noRagdolls->GetValue() ? 10 : 0;
        }
        if (wanted != 10 && !(wanted == 0 && mode == 10)) continue;
        mode = wanted;
        auto* alpha = entity->vtable->getAlphaProperty(entity);
        const int effect = wanted == 10 ? 0 : entity->Property<unsigned char>(sdk::BaseEntity::__prop_GetRenderFX);
        alpha->vtable->setRenderFX(alpha, effect, wanted, std::numeric_limits<float>::max(), 0);
    }
}

void EspOverlay::OnEspDraw(EspDraw& event) {
    UpdateSortedEntities(event);
    g_menuVisualsEsp->GetEntityWeapon()->nades->UpdateDecoyTracker();
    const double now = GetRealTime();
    auto& list = event.context->GetRenderList();
    for (const auto& entry : entities) {
        auto* entity = entry.entity;
        list.ColorModulation() = entity->networkable.vtable->isDormant(&entity->networkable)
            ? gfx::ColorF{0.75f, 0.75f, 0.75f, entry.alpha} : gfx::ColorF{1, 1, 1, 1};
        EspBuilder builder(this, event.context, now);
        builder.entity = reinterpret_cast<sdk::HandleEntity*>(entity);
        builder.previewModel = nullptr;
        auto* config = GetEspBuilderEntity(entity);
        const bool precise = config == g_menuVisualsEsp->GetEntityWeapon() ? config->box->IsEnabled() : config->box->IsPrecision();
        float left, top, right, bottom;
        const bool outside = !CalcEntityRect(entity, left, top, right, bottom, precise) || right < 0 || bottom < 0 || left > width || top > height;
        bool drawBox = true;
        const bool planted = entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false);
        const bool projectile = entity->IsA<sdk::BaseCSGrenadeProjectile>(true);
        if (outside) {
            const int mode = g_menuVisualsWorld->outOfView->GetValue();
            if (mode == 0 || !ShouldDrawOutOfView(entity)) continue;
            Vector3 origin;
            GetEntityOrigin(entity, &origin, nullptr);
            const auto center = entity->GetWorldSpaceCenter(&origin);
            float x, y, angle;
            CalcOutOfView({center.x - viewPosition.x, center.y - viewPosition.y, center.z - viewPosition.z}, &x, &y, &angle);
            left = RoundFloat(x - 16, 1);
            right = RoundFloat(x + 16, 1);
            top = RoundFloat(y - 16, 1);
            bottom = RoundFloat(y + 16, 1);
            const float offset = 16 * (planted ? 2.5f : projectile ? 1.75f : 0.125f);
            float dx = std::sin(angle) * offset, dy = std::cos(angle) * offset;
            gfx::CanvasRect pointer(&list, arrow.Get());
            pointer.SetRotation(DegToRad(180.0f) + angle);
            pointer.SetColor(config->GetBoxColor(entity));
            pointer.DrawFilled(dx + left + 6, dy + top + 6, dx + right - 6, dy + bottom - 6);
            if (mode == 1) continue;
            drawBox = false;
        }
        if (planted) {
            left = right = RoundFloat((left + right) * 0.5f, 1);
            top = bottom = RoundFloat((top + bottom) * 0.5f, 1);
            drawBox = false;
        }
        if (projectile) {
            const float x = RoundFloat((left + right) * 0.5f, 1);
            left = x - 10;
            right = x + 10;
            top = bottom = RoundFloat((top + bottom) * 0.5f, 1) + 16;
        }
        builder.SetBox(left, top, right, bottom, drawBox);
        for (auto* element : config->drawOrder)
            if (element->IsEnabled()) element->Render(builder);
        lua::ClsEspBuilder::GetInstance()->Reset();
        aw::lua::LibCallbacks::GetInstance()->Run("DrawESP", &builder);
    }
    list.ColorModulation() = {1, 1, 1, 1};
}
}
}
