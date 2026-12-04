#include "modelchams.hpp"
#include "common_modules.hpp"
#include "../csgo-hk-x86/spatial.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/studio_override.hpp"
#include "../csgo-sdk-x86/viewmodel.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/vis_chams_builder.hpp"
#include <algorithm>
#include <cstring>

namespace aw {
template<> csgo::mod::ModelChams* ModuleWithFactory<csgo::mod::ModelChams>::CreateModule() {
    return new csgo::mod::impl::ModelChams();
}
}
namespace aw::csgo::mod {
hk::StudioRender* g_studioRenderHook;
namespace impl {
ModelChams::ModelChams() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ModelChams::OnDrawModel);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ModelChams::OnDrawChamsModel);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ModelChams::OnDrawWorldLists);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &ModelChams::OnLevelInit);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ModelChams::OnDoPostScreenSpaceEffects);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &ModelChams::OnDoPostScreenSpaceEffectsFinish);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ModelChams::OnListLeavesInBox);
}

void ModelChams::LoadMaterials() {
    auto load = [](MaterialPair& pair, const char* shader, const char* script) {
        pair.visible.Init(script, shader);
        pair.occluded.Init(script, shader);
        pair.occluded.SetIgnoreZ(true);
    };
    load(flat, "UnlitGeneric", "\"UnlitGeneric\"\n{\n}");
    load(color, "VertexLitGeneric", "\"VertexLitGeneric\"\n{\n}");
    load(metallic, "VertexLitGeneric", R"vmt("VertexLitGeneric"
{
	"$envmap" "env_cubemap"
	"$envmaptint" "[1 1 1]"
})vmt");
    wireframe.Init("\"Wireframe\"\n{\n}", "Wireframe");
    load(glow, "VertexLitGeneric", R"vmt("VertexLitGeneric"
{
	"$envmap" "models/effects/cube_white"
	"$envmaptint" "[1 1 1]"
	"$envmapfresnel" "1"
	"$envmapfresnelminmaxexp" "[0 1 2]"
})vmt");
    load(pearlescent, "VertexLitGeneric", R"vmt("VertexLitGeneric"
{
	"$phong" "1"
	"$phongboost" "0"
	"$basemapalphaphongmask" "1"
	"$pearlescent" "1"
})vmt");
    load(bubble, "VertexLitGeneric", R"vmt("VertexLitGeneric"
{
	"$basetexture" "detail\dt_metal1"
	"$additive" "1"
	"$envmap" "Editor\cube_vertigo"
	"$envmaptint" "[1 1 1]"
})vmt");
}

ui::VisualsChamsBuilder* ModelChams::GetBuilder(sdk::BaseEntity* entity, ModelChamsType type) {
    if (!g_menuVisuals->IsMasterEnabled() || !entity) return nullptr;
    auto& page = *g_menuVisualsChams;
    auto* player = sdk::GetLocalPlayer();
    if (entity->IsA<sdk::CSPlayer>(true)) {
        if (player == entity) return type == ModelChamsType::Ghost ? page.ghost.get() : page.local.get();
        return player && player->IsEnemyTo(entity) ? page.enemy.get() : page.friendly.get();
    }
    if (entity->IsA<sdk::WeaponCSBase>(true)) return page.weapon.get();

    auto attachment = [&](sdk::BaseEntity* owner) {
        if (owner == player) return page.localAttachments.get();
        return player && player->IsEnemyTo(owner) ? page.enemyAttachments.get() : page.friendlyAttachments.get();
    };
    auto parent = [&] { return entity->Property<sdk::BaseHandle>(sdk::BaseEntity::__prop_GetMoveParent).Get(); };
    if (entity->IsBaseClass(sdk::BaseWeaponWorldModel::__table_DT_BaseWeaponWorldModel, false)) {
        auto* owner = parent();
        return owner && owner->IsA<sdk::CSPlayer>(true) ? attachment(owner) : page.weapon.get();
    }
    if (entity->IsBaseClass(sdk::BaseViewModel::__table_DT_BaseViewModel, true))
        return player->Property<bool>(sdk::CSPlayer::__prop_IsScoped) ? nullptr : page.localWeapon.get();
    if (entity->IsA<sdk::BaseAnimating>(true)) {
        auto* owner = parent();
        if (owner && owner->IsBaseClass(sdk::BaseViewModel::__table_DT_BaseViewModel, true))
            return player->Property<bool>(sdk::CSPlayer::__prop_IsScoped) ? nullptr : page.localArms.get();
    }
    if (auto* owner = parent(); owner && owner->IsA<sdk::CSPlayer>(true)) return attachment(owner);
    if (entity->IsA<sdk::BaseCSGrenadeProjectile>(true)) return page.nades.get();
    if (entity->IsBaseClass(sdk::CSRagdoll::__table_DT_CSRagdoll, false))
        return player && player->IsEnemyTo(entity) ? page.enemyRagdoll.get() : page.friendlyRagdoll.get();
    return nullptr;
}

bool ModelChams::ShouldChams(sdk::BaseEntity* entity) {
    auto* settings = GetBuilder(entity, ModelChamsType::Normal);
    return settings && settings->IsEnabled();
}

bool ModelChams::CanDrawEngineEffects() {
    if (g_menuVisualsOther->antiObs->GetValue()) return false;
    if (!g_menuVisualsOther->antiScreenshot->GetValue()) return true;
    auto* engine = sdk::EngineClient::Get();
    return !engine->vtable->isTakingScreenshot(engine);
}

bool ModelChams::IsRenderingAllowed(hk::DrawModelVars* draw) {
    if (draw) {
        if (auto* renderable = draw->info ? draw->info->clientEntity : nullptr) {
            auto* unknown = renderable->vtable->getUnknown(renderable);
            auto* entity = unknown->vtable->getBaseEntity(unknown);
            if (entity && entity->IsBaseClass(sdk::CSRagdoll::__table_DT_CSRagdoll, false)) {
                auto* list = sdk::ClientEntityList::Get();
                auto handle = entity->Property<unsigned>(sdk::CSRagdoll::__prop_GetPlayer);
                auto* networkable = list->vtable->getClientNetworkableFromHandle(list, handle);
                auto* owner = networkable ? networkable->vtable->getUnknown(networkable) : nullptr;
                auto* player = owner ? owner->vtable->getBaseEntity(owner) : nullptr;
                int team = player && player->IsA<sdk::CSPlayer>(false) ? player->GetTeamNumber() : 0;
                if (team != 2 && team != 3) {
                    draw->drawOriginal = false;
                    return false;
                }
            }
        }
        if (draw->flags & 0x200) return false;
    }
    return !drawingGlow && materialsLoaded && CanDrawEngineEffects();
}

ChamsMaterial* ModelChams::SelectMaterial(ui::ChamsMaterialType type, bool occluded) {
    using Type = ui::ChamsMaterialType;
    MaterialPair* pair;
    switch (type) {
    case Type::Flat: pair = &flat; break;
    case Type::Color: pair = &color; break;
    case Type::Metallic: pair = &metallic; break;
    case Type::Glow: pair = &glow; break;
    case Type::Pearlescent: pair = &pearlescent; break;
    case Type::Bubble: pair = &bubble; break;
    case Type::Wireframe: return &wireframe;
    default: return nullptr;
    }
    return occluded ? &pair->occluded : &pair->visible;
}

void ModelChams::OnDrawChamsModel(DrawChamsModel& event) {
    sdk::BaseEntity* entity = nullptr;
    if (auto* renderable = event.info->clientEntity) {
        auto* unknown = renderable->vtable->getUnknown(renderable);
        entity = unknown->vtable->getBaseEntity(unknown);
    }
    auto type = static_cast<ModelChamsType>(event.type);
    auto* settings = event.settings ? event.settings : GetBuilder(entity, type);
    if (!settings) return;
    event.drawOriginal = false;

    auto draw = [&] {
        auto original = g_studioRenderHook->GetOrgDrawModel();
        original(sdk::StudioRender::Get(), 0, event.results, event.info, event.bones,
                 event.flexWeights, event.delayedFlexWeights, *event.origin, event.flags);
    };
    auto pass = [&](ChamsMaterial* material, aw::ui::ColorPicker& picker) {
        sdk::StudioOverrideMaterial override(material->material);
        material->SetColor(picker.GetValue());
        draw();
    };
    if (auto* mat = SelectMaterial(settings->GetOccluded(), true)) pass(mat, *settings->occludedColor);
    const auto visible = settings->GetVisible();
    if (auto* mat = SelectMaterial(visible, false)) {
        pass(mat, *settings->visibleColor);
    } else if (visible != ui::ChamsMaterialType::Invisible &&
               (type == ModelChamsType::Normal || type == ModelChamsType::Preview)) {
        if (visible == ui::ChamsMaterialType::Textured) {
            auto tint = settings->visibleColor->GetValue().ToColorF() * 0.2f;
            float rgba[]{tint.r, tint.g, tint.b, 1.0f};
            sdk::StudioOverrideColor override(rgba);
            draw();
        } else {
            draw();
        }
    }
    if (auto* mat = SelectMaterial(settings->GetOverlay(), false)) pass(mat, *settings->wireframeColor);
}

void ModelChams::OnListLeavesInBox(hk::ListLeavesInBox& event) {
    // Slot six is the engine caller's return address above the query adapter's arguments.
    unsigned int instruction;
    std::memcpy(&instruction, event.callerStack[6], sizeof(instruction));
    if (instruction != 0x14244489) return;
    auto* renderable = event.info->renderable;
    if (!renderable || g_menuVisualsOther->disableFarModels->GetValue()) return;
    auto* unknown = renderable->vtable->getUnknown(renderable);
    if (!ShouldChams(unknown->vtable->getBaseEntity(unknown)) &&
        !g_commonLua->GetDrawModelCallbacks(true, true, false, false)) return;
    event.info->flags &= ~0x100u;
    event.mins = {-32768.0f, -32768.0f, -32768.0f};
    event.maxs = {32767.0f, 32767.0f, 32767.0f};
}

void ModelChams::OnDrawModel(hk::DrawModel& event) {
    if (!materialsLoaded) {
        LoadMaterials();
        materialsLoaded = true;
    }
    if (IsRenderingAllowed(&event)) {
        DrawChamsModel draw(event);
        static_cast<ModuleSystem*>(mgr)->RunCallbacks(draw);
    }
}
void ModelChams::OnDrawWorldLists(hk::DrawWorldLists&) {
    const int frame = sdk::GlobalVars::Client().framecount;
    if (lastWorldFrame == frame) return;
    lastWorldFrame = frame;
    if (!g_menuVisuals->IsMasterEnabled()) return;
    auto* list = sdk::ClientEntityList::Get();
    for (int index = 1; index <= list->vtable->getHighestEntityIndex(list); ++index) {
        auto* unknown = reinterpret_cast<sdk::ClientUnknown*>(list->vtable->getClientEntity(list, index));
        if (!unknown) continue;
        auto* entity = unknown->vtable->getBaseEntity(unknown);
        if (entity && (ShouldChams(entity) || g_commonLua->GetDrawModelCallbacks(true, true, false, false))
            && entity->IsA<sdk::BaseAnimating>(true)) {
            entity->Property<bool>(sdk::BaseAnimating::m_bCanUseFastPath) = false;
        }
    }
}
void ModelChams::OnLevelInit(hk::LevelInit&) { materialsLoaded = false; }

void ModelChams::OnDoPostScreenSpaceEffects(hk::DoPostScreenSpaceEffects&) {
    if (!g_menuVisuals->IsMasterEnabled() || !CanDrawEngineEffects()) return;
    drawingGlow = true;
    auto* manager = sdk::GetGlowObjectManager();
    for (int i = 0; i < manager->count; ++i) {
        auto& entry = manager->entries[i];
        auto* builder = GetBuilder(entry.entity, ModelChamsType::Normal);
        if (!builder || builder->GetGlow() == ui::ChamsGlowType::Off) continue;
        entry.renderWhenOccluded = true;
        entry.renderWhenUnoccluded = false;
        entry.style = 0;

        auto color = builder->glowColor->GetValue().ToColorF();
        if (builder->GetGlow() == ui::ChamsGlowType::Health && entry.entity->IsA<sdk::CSPlayer>(true)) {
            using GetMaxHealth = int (__thiscall *)(sdk::BaseEntity*);
            auto getMaxHealth = reinterpret_cast<const GetMaxHealth*>(entry.entity->vtable)[sdk::BaseEntity::m_GetMaxHealth];
            float health = static_cast<float>(entry.entity->Property<int>(sdk::BasePlayer::__prop_GetHealth));
            const float ratio = health / getMaxHealth(entry.entity);
            const float fraction = ratio <= 1.0f ? std::max(0.0f, ratio) : 1.0f;
            auto gradient = gfx::InterpolateColor(builder->lowHealth->GetValue().ToColorF(),
                                                  builder->highHealth->GetValue().ToColorF(), fraction);
            color.r = gradient.r;
            color.g = gradient.g;
            color.b = gradient.b;
        }
        constexpr float scale = 1.0f / 255;
        entry.color = {color.r * scale, color.g * scale, color.b * scale};
        entry.alpha = color.a * scale;
    }
}
void ModelChams::OnDoPostScreenSpaceEffectsFinish(hk::DoPostScreenSpaceEffects&) { drawingGlow = false; }
}
}
