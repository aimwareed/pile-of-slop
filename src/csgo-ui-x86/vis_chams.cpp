#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "vis_chams_builder.hpp"
#include "gamesceneview.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../csgo-x86/common_ui.hpp"
#include "../csgo-x86/draw_chams_model.hpp"
#include "../csgo-x86/gamescene_entity.hpp"
#include "../csgo-x86/gamescene_renderer.hpp"
#include <limits>

namespace aw::csgo::ui {
class VisualsChamsEntity : public mod::GameSceneEntity {
public:
    ~VisualsChamsEntity() override = default;
    void PreDrawModel(hk::DrawModel& event) override;
};

void VisualsChamsEntity::PreDrawModel(hk::DrawModel& event) {
    mod::DrawChamsModel draw(event);
    draw.type = 4;
    auto& page = *mod::g_menuVisualsChams;
    auto* header = event.info->header;
    auto* selected = page.builders[page.selected];
    if (header == page.player->base.header) {
        draw.settings = selected;
        if (selected == page.enemyAttachments.get()) draw.settings = page.enemy.get();
        else if (selected == page.friendlyAttachments.get()) draw.settings = page.friendly.get();
        else if (selected == page.localAttachments.get()) draw.settings = page.local.get();
    } else if (page.player->IsMergedStudioHdr(header) && page.selected < 13) {
        if (page.selected < 5) draw.settings = page.enemyAttachments.get();
        else if (page.selected < 8) draw.settings = page.friendlyAttachments.get();
        else draw.settings = page.localAttachments.get();
    } else if (header == page.droppedWeapon->base.header && page.selected >= 13) {
        draw.settings = page.weapon.get();
    } else if (header == page.grenade->base.header) {
        draw.settings = page.nades.get();
    } else if (header == page.viewModel->base.header) {
        if (selected == page.localWeapon.get()) draw.settings = selected;
    } else if (page.viewModel->IsMergedStudioHdr(header) && selected == page.localArms.get()) {
        draw.settings = selected;
    }
    GetModuleSystem()->RunCallbacks(draw);
}

void VisualsChams::BuildScene() {
    player = std::make_unique<VisualsChamsEntity>();
    player->SetBaseModel("models/player/custom_player/legacy/tm_leet_variantb.mdl");
    player->AddMergedModel("models/weapons/w_rif_ak47.mdl");
    player->SetOrigin({0, 0, -36});
    droppedWeapon = std::make_unique<VisualsChamsEntity>();
    droppedWeapon->SetBaseModel("models/weapons/w_rif_ak47_dropped.mdl");
    droppedWeapon->SetOrigin({0, 16, -24});
    droppedWeapon->SetAngles({0, -75, 90});
    grenade = std::make_unique<VisualsChamsEntity>();
    grenade->SetBaseModel("models/weapons/w_eq_molotov_dropped.mdl");
    rock = std::make_unique<VisualsChamsEntity>();
    rock->SetBaseModel("models/props/de_inferno/hr_i/rock_collection/rock_collection_b.mdl");
    rock->SetOrigin({-22, 12, 8});
    viewModel = std::make_unique<VisualsChamsEntity>();
    viewModel->SetBaseModel("models/weapons/v_rif_ak47.mdl");
    viewModel->AddMergedModel("models/weapons/t_arms.mdl");
    viewModel->followCamera = true;
    for (auto* model : {rock.get(), player.get(), droppedWeapon.get(), grenade.get(), viewModel.get()})
        scene->AttachEntity(model);
}

VisualsChams::VisualsChams(aw::ui::ObjectBase* parent) : Tab(parent) {
    preview = detail::makeGroup(this, {16, 16, 376, 376}, "Preview");
    preview->SetFixedHeight(true);
    scene = mod::g_gameSceneRenderer->CreateScene();
    scene->distance = 150;
    scene->width = 344;
    scene->height = 312;
    scene->fov = 90;
    BuildScene();
    view = std::make_unique<GameSceneView>(preview.get(), scene.get());
    view->SetRect(0, 0, 344, 312);
    view->angles = {15, 155, 0};
    view->minAngles = {-45, std::numeric_limits<float>::lowest(), 0};
    view->maxAngles = {45, std::numeric_limits<float>::max(), 0};
    view->minZoom = 0.5f;
    view->maxZoom = 4.5f;
    view->zoom = 3;

    filter = detail::makeGroup(this, {408, 16, 216, 496}, "Filter");
    filter->SetFixedHeight(true);
    selection = std::make_unique<aw::ui::Listbox>(filter.get());
    selection->SetRect(0, 0, 184, 432);

    auto add = [&](const char* category, const char* label, const char* key, ChamsEntityType type) {
        auto builder = std::make_unique<VisualsChamsBuilder>(this, type);
        std::string name = "\xff\x01\x02";
        name.append(category).append(" - ").append("\xff\x01\x03").append(label);
        builder->SetName(name, key);
        builder->SetPos(16, 408);
        builders.push_back(builder.get());
        return builder;
    };
    using E = ChamsEntityType;
    using M = ChamsMaterialType;
    using G = ChamsGlowType;
    enemy = add("Enemy", "Model", "enemy", E::Player);
    enemy->SetDefaultColors({239, 199, 53, 255}, {255, 5, 5, 255}, {239, 199, 53, 150});
    enemy->SetDefaultMaterials(M::Flat, M::Textured, M::Off);
    enemy->SetDefaultGlow(G::Off, {255, 150, 0, 155});

    enemyAttachments = add("Enemy", "Attachments", "enemyattachments", E::Other);
    enemyAttachments->SetDefaultColors({240, 55, 80, 255}, {193, 149, 0, 255}, {239, 199, 53, 150});
    enemyAttachments->SetDefaultMaterials(M::Flat, M::Textured, M::Off);
    enemyAttachments->SetGlowDisabled();

    enemyRagdoll = add("Enemy", "Ragdoll", "enemyragdoll", E::Other);
    enemyRagdoll->SetDefaultColors({240, 55, 80, 255}, {239, 199, 53, 255}, {239, 199, 53, 150});
    enemyRagdoll->SetGlowDisabled();

    backtrack = add("Enemy", "Backtrack", "backtrack", E::Other);
    backtrack->SetDefaultColors({45, 165, 200, 150}, {141, 87, 208, 150}, {45, 165, 200, 150});
    backtrack->SetDefaultMaterials(M::Off, M::Off, M::Off);
    backtrack->SetGlowDisabled();

    onShot = add("Enemy", "On Shot", "onshot", E::Other);
    onShot->SetDefaultColors({45, 165, 200, 150}, {141, 87, 208, 150}, {45, 165, 200, 150});
    onShot->SetDefaultMaterials(M::Off, M::Off, M::Off);
    onShot->SetGlowDisabled();

    friendly = add("Friendly", "Model", "friendly", E::Player);
    friendly->SetDefaultColors({48, 210, 55, 255}, {0, 21, 255, 255}, {48, 194, 55, 150});
    friendly->SetDefaultMaterials(M::Flat, M::Textured, M::Off);
    friendly->SetDefaultGlow(G::Off, {70, 103, 191, 145});

    friendlyAttachments = add("Friendly", "Attachments", "friendlyattachments", E::Other);
    friendlyAttachments->SetDefaultColors({41, 121, 231, 255}, {0, 255, 0, 255}, {48, 194, 55, 150});
    friendlyAttachments->SetDefaultMaterials(M::Flat, M::Textured, M::Off);
    friendlyAttachments->SetGlowDisabled();

    friendlyRagdoll = add("Friendly", "Ragdoll", "friendlyragdoll", E::Other);
    friendlyRagdoll->SetDefaultColors({41, 121, 231, 255}, {48, 210, 55, 255}, {48, 194, 55, 150});
    friendlyRagdoll->SetGlowDisabled();

    local = add("Local", "Model", "local", E::Player);
    local->SetDefaultColors({147, 149, 166, 150}, {0, 21, 255, 255}, {255, 255, 255, 25});
    local->SetDefaultMaterials(M::Off, M::Textured, M::Off);
    local->SetDefaultGlow(G::Off, {70, 103, 191, 145});

    localWeapon = add("Local", "Viewmodel Weapon", "localweapon", E::Weapon);
    localWeapon->SetGlowDisabled();

    localArms = add("Local", "Viewmodel Arms", "localarms", E::Other);
    localArms->SetGlowDisabled();

    localAttachments = add("Local", "Attachments", "localattachments", E::Other);
    localAttachments->SetDefaultColors({15, 196, 255, 255}, {197, 5, 0, 255}, {15, 153, 255, 150});
    localAttachments->SetDefaultMaterials(M::Off, M::Textured, M::Off);
    localAttachments->SetGlowDisabled();

    ghost = add("Local", "Ghost", "ghost", E::Other);
    ghost->SetDefaultColors({147, 149, 166, 150}, {191, 194, 223, 102}, {255, 255, 255, 25});
    ghost->SetDefaultMaterials(M::Off, M::Flat, M::Wireframe);
    ghost->SetGlowDisabled();

    weapon = add("Other", "Weapon", "weapon", E::Weapon);
    weapon->SetDefaultColors({102, 152, 46, 255}, {102, 152, 46, 255}, {255, 255, 255, 39});
    weapon->SetDefaultMaterials(M::Off, M::Off, M::Wireframe);
    weapon->SetDefaultGlow(G::Color, {255, 180, 0, 179});

    nades = add("Other", "Nades", "nades", E::Attachment);
    nades->SetDefaultColors({255, 152, 46, 255}, {255, 152, 46, 255}, {255, 255, 255, 39});
    nades->SetDefaultMaterials(M::Color, M::Off, M::Wireframe);
    nades->SetDefaultGlow(G::Color, {255, 0, 0, 179});

    std::vector<std::string> labels;
    for (auto* builder : builders) labels.push_back(builder->GetName());
    selection->SetOptions(labels);
}

VisualsChams::~VisualsChams() = default;
void VisualsChams::Update(aw::ui::ObjectUpdate& update) {
    selected = static_cast<int>(selection->GetSelected());
    if (selected != previousSelection) {
        previousSelection = selected;
        for (std::size_t i = 0; i < builders.size(); ++i)
            builders[i]->SetFlag(aw::ui::ObjectFlag::Hidden, i != selected, false);
        auto* builder = builders[selected];
        builder->UpdateGlowColorOptions();
        droppedWeapon->enabled = builder == weapon.get();
        grenade->enabled = builder == nades.get();
        viewModel->enabled = builder == localArms.get() || builder == localWeapon.get();
        rock->enabled = !viewModel->enabled;
        player->enabled = !droppedWeapon->enabled && !grenade->enabled && !viewModel->enabled;
    }
    Tab::Update(update);
}
}
