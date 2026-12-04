#include "esp_overlay.hpp"
#include "common_ui.hpp"
#include "dangerzoneutils.hpp"
#include "esp_entity_base.hpp"
#include "esp_extender.hpp"
#include "replicated_gamestate.hpp"
#include "replicated_player.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod::impl {
EspEntityBase* EspOverlay::GetEspBuilderEntity(sdk::BaseEntity* entity) {
    if (!entity->IsA<sdk::CSPlayer>(true)) return g_menuVisualsEsp->GetEntityWeapon();
    auto* local = sdk::GetLocalPlayer();
    if (!local || local->IsEnemyTo(entity)) return g_menuVisualsEsp->GetEntityEnemy();
    return g_menuVisualsEsp->GetEntityFriendly();
}
bool EspOverlay::IsValidFilteredEntity(sdk::BaseEntity* entity) {
    if (!entity || entity == sdk::GetLocalPlayer()) return false;
    if (entity->IsA<sdk::CSPlayer>(true) || entity->IsA<sdk::WeaponCSBase>(true)) return true;
    auto& dz = g_menuVisualsEsp->GetEntityWeapon()->dangerZone;
    if (dz && dz->IsDzItems() && DangerZoneUtils::IsItem(entity)) return true;
    if (dz && dz->IsDzTurret() && DangerZoneUtils::IsTurret(entity)) return true;
    return entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false) ||
           entity->IsA<sdk::BaseCSGrenadeProjectile>(true) || entity->IsBaseClass(sdk::EconEntity::__table_DT_EconEntity, false);
}
bool EspOverlay::IsValidRenderEntity(sdk::BaseEntity* entity) {
    auto* local = sdk::GetLocalPlayer();
    if (entity == local) return false;
    if (entity->IsA<sdk::CSPlayer>(true)) {
        auto& net = entity->networkable;
        if (!net.vtable->isDormant(&net)) return static_cast<sdk::CSPlayer*>(entity)->IsAlive();
        auto* resource = sdk::PlayerResource::Get();
        return !resource || resource->Property<bool>(sdk::PlayerResource::__prop_IsAlive + net.vtable->entityIndex(&net));
    }
    if (entity->IsA<sdk::WeaponCSBase>(true)) return !entity->Property<sdk::BaseHandle>(sdk::BaseEntity::__prop_GetOwnerEntity).Get();
    if (entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false))
        return g_menuVisualsEsp->GetEntityWeapon()->c4Timer->IsEnabled();
    if (entity->IsBaseClass(sdk::EconEntity::__table_DT_EconEntity, false)) {
        if (entity->Property<unsigned short>(sdk::EconEntity::__prop_GetItemDefinitionIndex) != 55) return false;
        const auto& kit = g_menuVisualsEsp->GetEntityWeapon()->defuser;
        return kit && kit->IsEnabled() && local->GetTeamNumber() == 3 && local->IsAlive() && !local->Property<bool>(sdk::CSPlayer::__prop_HasDefuser);
    }
    return !entity->IsA<sdk::BaseCSGrenadeProjectile>(true) || !entity->Property<int>(sdk::BaseCSGrenadeProjectile::__prop_GetExplodeEffectTickBegin);
}
bool EspOverlay::ShouldDrawOutOfView(sdk::BaseEntity* entity) {
    if (entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false) ||
        (entity->IsA<sdk::BaseCSGrenadeProjectile>(true) &&
         !entity->Property<int>(sdk::BaseCSGrenadeProjectile::__prop_GetExplodeEffectTickBegin))) return true;
    auto* local = sdk::GetLocalPlayer();
    return (!local || local->IsEnemyTo(entity)) && entity->IsA<sdk::CSPlayer>(true);
}
void EspOverlay::GetEntityOrigin(sdk::BaseEntity* entity, Vector3* origin, EulerAngles* angles) {
    if (origin) {
        if (entity->networkable.vtable->isDormant(&entity->networkable)) {
            auto* track = g_entityExtender->GetEntityTrack(entity);
            *origin = track ? track->origin : entity->vtable->getAbsOrigin(entity);
        } else {
            *origin = entity->vtable->getAbsOrigin(entity);
            if (g_menuRagebot->IsMasterEnabled() && g_menuRageAimbot->resolver->GetValue()) {
                auto* player = entity->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(entity) : nullptr;
                if (auto* replicated = g_replicatedState->GetPlayer(player)) *origin = replicated->GetAbsOrigin();
            }
        }
    }
    if (angles) {
        const auto& rotation = entity->vtable->getAbsAngles(entity);
        *angles = {rotation.x, rotation.y, rotation.z};
    }
}
bool EspOverlay::CalcEntityRect(sdk::BaseEntity* entity, float& left, float& top, float& right, float& bottom, bool precise) {
    Vector3 origin, mins, maxs;
    EulerAngles angles;
    GetEntityOrigin(entity, &origin, &angles);
    GetEntityBounds(entity, &mins, &maxs);
    using Predicate = bool (__thiscall *)(sdk::BaseEntity*);
    const bool playerBox = reinterpret_cast<const Predicate*>(entity->vtable)[sdk::BaseEntity::m_IsNPC - 2](entity);
    if ((playerBox && precise) || (!playerBox && entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false))) {
        auto* anim = entity->vtable->getBaseAnimating(entity);
        if (!anim) return false;
        auto* studio = anim->GetStudioHdr();
        if (!studio) return false;
        Matrix3x4 bones[256];
        auto& renderable = anim->renderable;
        if (!renderable.vtable->setupBones(&renderable, bones, 256, 256, sdk::GlobalVars::Client().curtime)) return false;
        return EspProjection::CalcEntityRect(studio, bones, viewAngles, mins, maxs, EntityRectType::Hitboxes, left, top, right, bottom);
    }
    const Matrix3x4 transform(angles, origin);
    auto type = EntityRectType::Oriented;
    if (playerBox) type = EntityRectType::AxisAligned;
    else if (entity->IsA<sdk::WeaponCSBase>(true) && !precise) type = EntityRectType::Label;
    return EspProjection::CalcEntityRect(nullptr, &transform, viewAngles, mins, maxs, type, left, top, right, bottom);
}
void EspOverlay::CalcOutOfView(const Vector3& direction, float* x, float* y, float* angle) {
    *angle = DegToRad((direction.YawAngle() - viewAngles.yaw) + 180.0f);
    float scale = std::clamp(g_menuVisualsWorld->outOfViewScale->GetValue() * 0.01f, 0.1f, 1.0f);
    float radius = std::sqrt(width * width + height * height) * scale * 0.5f;
    *x = std::min(std::max(width * 0.5f + std::sin(*angle) * radius, 32.0f), width - 32);
    *y = std::min(std::max(height * 0.5f + std::cos(*angle) * radius, 32.0f), height - 32);
}
void EspOverlay::UpdateSortedEntities(EspDraw& event) {
    g_entityExtender->Update(GetGlobalTimer().GetElapsedSeconds());
    entities.clear();
    for (auto* entity : *event.entities) {
        if (!IsValidRenderEntity(entity)) continue;
        float alpha = 1;
        if (entity->networkable.vtable->isDormant(&entity->networkable)) {
            const auto& dormant = GetEspBuilderEntity(entity)->dormant;
            if (!dormant || !dormant->IsEnabled() || !g_entityExtender->OnDormant(entity)) continue;
            alpha = std::clamp(1 - g_entityExtender->GetDormantTime(entity) * 0.5f, 0.0f, 1.0f);
        } else g_entityExtender->OnActive(entity);
        Vector3 origin;
        GetEntityOrigin(entity, &origin, nullptr);
        const auto& row = worldToClip.m[3];
        float depth = (origin.z * row[2] + row[3]) + (origin.y * row[1] + origin.x * row[0]);
        entities.push_back({entity, depth, alpha});
    }
    std::sort(entities.begin(), entities.end(), [](const auto& a, const auto& b) { return a.depth > b.depth; });
}
}
