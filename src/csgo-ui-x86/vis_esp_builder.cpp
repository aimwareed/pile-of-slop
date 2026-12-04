#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "espsceneview.hpp"
#include "../csgo-x86/esp_entity_base.hpp"
#include "../csgo-x86/gamescene_entity.hpp"
#include "../csgo-x86/gamescene_renderer.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <limits>

namespace aw::csgo::ui {
VisualsEspBuilder::VisualsEspBuilder(aw::ui::ObjectBase* parent) : Tab(parent) {
    preview = detail::makeGroup(this, {16, 16, 296, 296}, "Preview");
    preview->SetFlag(aw::ui::ObjectFlag::ScrollWithTab, true, false);

    terrorist = std::make_unique<mod::GameSceneEntity>();
    terrorist->SetBaseModel("models/player/custom_player/legacy/tm_leet_variantc.mdl");
    terrorist->AddMergedModel("models/weapons/w_rif_ak47.mdl");
    terrorist->SetOrigin({0, 0, -36});
    counterTerrorist = std::make_unique<mod::GameSceneEntity>();
    counterTerrorist->SetBaseModel("models/player/custom_player/legacy/ctm_idf_variantb.mdl");
    counterTerrorist->AddMergedModel("models/weapons/w_rif_m4a1_s.mdl");
    counterTerrorist->SetOrigin({0, 0, -36});
    droppedWeapon = std::make_unique<mod::GameSceneEntity>();
    droppedWeapon->SetBaseModel("models/weapons/w_rif_ak47_dropped.mdl");
    droppedWeapon->SetOrigin({0, 0, 0});
    droppedWeapon->SetAngles({0, 0, 90});

    scene = mod::g_gameSceneRenderer->CreateScene();
    scene->distance = 150;
    scene->width = 264;
    scene->height = 296;
    scene->fov = 90;
    scene->AttachEntity(terrorist.get());
    scene->AttachEntity(counterTerrorist.get());
    scene->AttachEntity(droppedWeapon.get());
    terrorist->enabled = true;
    counterTerrorist->enabled = false;
    droppedWeapon->enabled = false;
    view = std::make_unique<EspSceneView>(preview.get(), scene.get());
    view->SetRect(0, 0, 264, 296);
    view->angles = {30, 125, 0};
    view->minAngles = {-45, std::numeric_limits<float>::lowest(), 0};
    view->maxAngles = {45, std::numeric_limits<float>::max(), 0};
    view->minZoom = 0.5f;
    view->maxZoom = 3.5f;
    view->zoom = 1;
    view->model = terrorist.get();
    selection = std::make_unique<aw::ui::Combobox>(preview.get());
    selection->SetName("Selection");
    selection->SetRect(0, automatic, 264, automatic);
    selection->SetOptions({"Enemy", "Friendly", "Weapon"});
    selection->SetDefaultValue(0);

    enemy = std::make_unique<mod::EspEntityEnemy>(this);
    enemy->SetName("Enemy", "enemy");
    enemy->Build();
    enemy->SetFlag(aw::ui::ObjectFlag::Hidden, false, false);
    friendly = std::make_unique<mod::EspEntityFriend>(this);
    friendly->SetName("Friend", "friendly");
    friendly->Build();
    friendly->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);
    weapon = std::make_unique<mod::EspEntityWeapon>(this);
    weapon->SetName("Weapon", "weapon");
    weapon->Build();
    weapon->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);
}
VisualsEspBuilder::~VisualsEspBuilder() = default;
mod::EspEntityEnemy* VisualsEspBuilder::GetEntityEnemy() { return enemy.get(); }
mod::EspEntityFriend* VisualsEspBuilder::GetEntityFriendly() { return friendly.get(); }
mod::EspEntityWeapon* VisualsEspBuilder::GetEntityWeapon() { return weapon.get(); }
mod::EspEntityBase* VisualsEspBuilder::GetSelectedEntity() {
    switch (selection->GetValue()) {
    case 0: return enemy.get();
    case 1: return friendly.get();
    case 2: return weapon.get();
    default: return nullptr;
    }
}
void VisualsEspBuilder::Update(aw::ui::ObjectUpdate& update) {
    if (auto* selected = GetSelectedEntity()) {
        int value = selection->GetValue();
        if (value == 2) {
            view->model = droppedWeapon.get();
        } else {
            auto* player = sdk::GetLocalPlayer();
            bool onTerroristTeam = player && player->GetTeamNumber() == 2;
            view->model = (value == 0) == onTerroristTeam ? counterTerrorist.get() : terrorist.get();
        }
        if (previousSelection != value) {
            previousSelection = value;
            terrorist->enabled = view->model == terrorist.get();
            counterTerrorist->enabled = view->model == counterTerrorist.get();
            droppedWeapon->enabled = view->model == droppedWeapon.get();
            enemy->SetFlag(aw::ui::ObjectFlag::Hidden, selected != enemy.get(), false);
            friendly->SetFlag(aw::ui::ObjectFlag::Hidden, selected != friendly.get(), false);
            weapon->SetFlag(aw::ui::ObjectFlag::Hidden, selected != weapon.get(), false);
        }
    }
    Tab::Update(update);
}
}
