#include "esp_drawhelper.hpp"
#include "common_ui.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/inferno.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>

namespace aw {
template<> csgo::mod::EspDrawHelper* ModuleWithFactory<csgo::mod::EspDrawHelper>::CreateModule() {
    return new csgo::mod::impl::EspDrawHelper();
}
}
namespace aw::csgo::mod::impl {
EspDrawHelper::EspDrawHelper() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 10000, CallbackFlags::Default, &EspDrawHelper::OnInit);
    system->RegisterCallback(this, -100, CallbackFlags::Default, &EspDrawHelper::OnRender);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspDrawHelper::OnAddEntity);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspDrawHelper::OnRemoveEntity);
}
EspDrawHelper::~EspDrawHelper() = default;
void EspDrawHelper::OnInit(CommonInit&) {
    auto* list = sdk::ClientEntityList::Get();
    for (int i = 1; i <= list->vtable->getHighestEntityIndex(list); ++i)
        if (auto* entity = list->vtable->getClientEntity(list, i)) ValidateAndAddEntity(entity);
}
void EspDrawHelper::ValidateAndAddEntity(sdk::BaseEntity* entity) {
    if (g_espOverlay->IsValidFilteredEntity(entity)) {
        if (entity->IsA<sdk::CSPlayer>(true)) {
            auto* player = static_cast<sdk::CSPlayer*>(entity);
            players.emplace_back(player);
        } else if (entity->IsA<sdk::BaseCSGrenadeProjectile>(true)) {
            auto* projectile = static_cast<sdk::BaseCSGrenadeProjectile*>(entity);
            projectiles.emplace_back(projectile);
        }
        entities.emplace_back(entity);
    } else if (entity->IsBaseClass(sdk::Inferno::__table_DT_Inferno, false)) {
        auto* inferno = static_cast<sdk::Inferno*>(entity);
        infernos.emplace_back(inferno);
    }
}
void EspDrawHelper::OnAddEntity(hk::OnAddEntityCallback& event) { ValidateAndAddEntity(event.entity); }
void EspDrawHelper::OnRemoveEntity(hk::OnRemoveEntityCallback& event) {
    std::erase(entities, event.entity);
    std::erase(players, event.entity);
    std::erase(projectiles, event.entity);
    std::erase(infernos, event.entity);
}
void EspDrawHelper::OnRender(gfx::RenderFrame& frame) {
    if (!g_menuVisuals->IsMasterEnabled()) return;
    if (g_menuVisualsOther->antiScreenshot->GetValue()) {
        auto* engine = sdk::EngineClient::Get();
        if (engine->vtable->isTakingScreenshot(engine)) return;
    }
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    EspDraw event;
    event.context = frame.context;
    event.local = local;
    event.entities = &entities;
    event.players = &players;
    event.projectiles = &projectiles;
    event.infernos = &infernos;
    GetModuleSystem()->RunCallbacks(event);
}
}
