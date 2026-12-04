#include "cls_entity.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-x86/dangerzoneutils.hpp"

namespace aw::csgo::lua {
using aw::lua::ClsVector3;
using aw::lua::State;
using sdk::BaseHandle;
namespace {
sdk::WeaponCSBase* getWeapon(BaseHandle* handle) {
    auto* entity = handle->Get();
    if (!entity) return nullptr;
    if (!entity->IsA<sdk::WeaponCSBase>(true)) {
        if (!entity->IsA<sdk::CSPlayer>(true)) return nullptr;
        entity = entity->Property<BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    }
    return reinterpret_cast<sdk::WeaponCSBase*>(entity);
}

bool setupBones(sdk::BaseEntity* entity, Matrix3x4 (&bones)[256]) {
    return entity->renderable.vtable->setupBones(&entity->renderable, bones, 256, 0xfff00,
                                                  sdk::GlobalVars::Client().curtime);
}
}

void ClsEntity::__tostring(BaseHandle* handle, State& state) {
    auto* entity = handle->Get();
    if (!entity) return;
    if (entity->IsA<sdk::WeaponCSBase>(true)) {
        auto id = reinterpret_cast<sdk::WeaponCSBase*>(entity)->GetItemDefinitionIndex();
        if (auto* definition = sdk::GetItemSystem()->GetItemDefinitionByIndex(id))
            state.PushString(definition->name);
    } else if (mod::DangerZoneUtils::IsItem(entity) || mod::DangerZoneUtils::IsTurret(entity)) {
        state.PushString(mod::DangerZoneUtils::GetName(entity));
    } else {
        auto& net = entity->networkable;
        auto* engine = sdk::EngineClient::Get();
        sdk::PlayerInfo info;
        if (engine->vtable->getPlayerInfo(engine, net.vtable->entityIndex(&net), &info))
            state.PushString(info.name);
        else
            state.PushString(net.vtable->getClientClass(&net)->name);
    }
}

void ClsEntity::GetName(BaseHandle* handle, State& state) { __tostring(handle, state); }
void ClsEntity::GetModelName(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) {
        const void* model = entity->renderable.vtable->getModel(&entity->renderable);
        state.PushString(static_cast<const char*>(model) + 4);
    }
}
void ClsEntity::GetClass(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get())
        state.PushString(entity->networkable.vtable->getClientClass(&entity->networkable)->name);
}
void ClsEntity::GetIndex(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get())
        state.PushInteger(entity->networkable.vtable->entityIndex(&entity->networkable));
}
void ClsEntity::GetTeamNumber(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) state.PushInteger(entity->GetTeamNumber());
}
void ClsEntity::GetAbsOrigin(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) ClsVector3::Push(state, entity->vtable->getAbsOrigin(entity));
}
void ClsEntity::GetAbsAngles(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) ClsVector3::Push(state, entity->vtable->getAbsAngles(entity));
}
void ClsEntity::GetMins(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) {
        auto* collision = entity->vtable->getCollideable(entity);
        ClsVector3::Push(state, collision->vtable->mins(collision));
    }
}
void ClsEntity::GetMaxs(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) {
        auto* collision = entity->vtable->getCollideable(entity);
        ClsVector3::Push(state, collision->vtable->maxs(collision));
    }
}
void ClsEntity::GetBonePosition(BaseHandle* handle, State& state) {
    if (state.GetArgCount() < 2) return;
    unsigned index = state.GetInteger(2);
    if (index >= 256) return;
    auto* entity = handle->Get();
    if (!entity || !entity->IsA<sdk::BaseAnimating>(true)) return;
    alignas(16) Matrix3x4 bones[256];
    if (setupBones(entity, bones)) ClsVector3::Push(state, bones[index].Position());
}
void ClsEntity::GetHitboxPosition(BaseHandle* handle, State& state) {
    if (state.GetArgCount() < 2) return;
    int index = state.GetInteger(2);
    auto* entity = handle->Get();
    if (!entity || !entity->IsA<sdk::BaseAnimating>(true)) return;
    auto* hitbox = static_cast<sdk::BaseAnimating*>(entity)->GetHitbox(index);
    if (!hitbox) return;
    alignas(16) Matrix3x4 bones[256];
    if (setupBones(entity, bones)) {
        Vector3 center{(hitbox->mins.x + hitbox->maxs.x) * 0.5f,
                       (hitbox->mins.y + hitbox->maxs.y) * 0.5f,
                       (hitbox->mins.z + hitbox->maxs.z) * 0.5f};
        ClsVector3::Push(state, center.Transform(bones[hitbox->bone]));
    }
}
void ClsEntity::GetHealth(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get(); entity && entity->IsA<sdk::BasePlayer>(true))
        state.PushInteger(entity->Property<int>(sdk::BasePlayer::__prop_GetHealth));
}
void ClsEntity::GetMaxHealth(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) {
        using Getter = int (__thiscall *)(sdk::BaseEntity*);
        auto getter = reinterpret_cast<const Getter*>(entity->vtable)[sdk::BaseEntity::m_GetMaxHealth];
        state.PushInteger(getter(entity));
    }
}
void ClsEntity::IsPlayer(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get()) state.PushBoolean(entity->IsA<sdk::BasePlayer>(true));
}
void ClsEntity::IsAlive(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get(); entity && entity->IsA<sdk::BasePlayer>(true))
        state.PushBoolean(static_cast<sdk::BasePlayer*>(entity)->IsAlive());
}
void ClsEntity::IsDormant(BaseHandle* handle, State& state) {
    if (auto* entity = handle->Get())
        state.PushBoolean(entity->networkable.vtable->isDormant(&entity->networkable));
}
void ClsEntity::GetWeaponID(BaseHandle* handle, State& state) {
    if (auto* weapon = getWeapon(handle)) state.PushInteger(weapon->GetItemDefinitionIndex());
}
void ClsEntity::GetWeaponType(BaseHandle* handle, State& state) {
    if (auto* weapon = getWeapon(handle)) state.PushInteger(weapon->GetCSWpnData()->type);
}
void ClsEntity::GetWeaponSpread(BaseHandle* handle, State& state) {
    if (auto* weapon = getWeapon(handle)) state.PushNumber(weapon->GetSpread(false));
}
void ClsEntity::GetWeaponInaccuracy(BaseHandle* handle, State& state) {
    if (auto* weapon = getWeapon(handle)) state.PushNumber(weapon->GetInaccuracy());
}
}
