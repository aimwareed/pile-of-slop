#include "csplayer.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <new>
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw {
template<> csgo::hk::CSPlayer* ModuleWithFactory<csgo::hk::CSPlayer>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::CSPlayer();
}
}

namespace aw::csgo::hk::impl {
CSPlayer::CSPlayer() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    const auto flags = CallbackFlags::Default;
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnHook);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnUnhook);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnEyePosition);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnEyeAngles);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnPostThink);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnPostDataUpdate);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnDataChanged);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnUpdateClientSideAnimation);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnSetupBones);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnLatchInterpVars);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnCalcView);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnAddEntity);
    system->RegisterCallback(this, 0, flags, &CSPlayer::OnRemoveEntity);
}

CSPlayer::~CSPlayer() {
    playerTable.Unhook(true);
    renderableTable.Unhook(true);
    networkableTable.Unhook(true);
}

void** CSPlayer::GetOldVTable() {
    return playerTable.GetOriginalTable();
}

CSPlayer::UpdateAnimationFn CSPlayer::GetOrgUpdateClientSideAnimation() {
    return updateAnimation;
}

void CSPlayer::HookEntity(sdk::CSPlayer* player) {
    if (!player) return;
    if (playerTable.GetTable()) {
        if (player->vtable != reinterpret_cast<decltype(player->vtable)>(playerTable.GetTable())) {
            player->vtable = reinterpret_cast<decltype(player->vtable)>(playerTable.GetTable());
            player->renderable.vtable = reinterpret_cast<decltype(player->renderable.vtable)>(renderableTable.GetTable());
            player->networkable.vtable = reinterpret_cast<decltype(player->networkable.vtable)>(networkableTable.GetTable());
        }
    } else {
        playerTable.Hook(player);
        renderableTable.Hook(&player->renderable);
        networkableTable.Hook(&player->networkable);
        auto bind = [](aw::hk::VTable& table, int slot, auto entry, auto& original) {
            table.HookMethod(slot, reinterpret_cast<void*>(entry), reinterpret_cast<void**>(&original));
        };
        bind(playerTable, sdk::BasePlayer::m_EyePosition, &HkEyePosition, eyePosition);
        bind(playerTable, sdk::BasePlayer::m_EyeAngles, &HkEyeAngles, eyeAngles);
        bind(playerTable, sdk::BasePlayer::m_PostThink, &HkPostThink, postThink);
        playerTable.HookMethod(sdk::BaseEntity::m_ShouldCollide, reinterpret_cast<void*>(&HkShouldCollide), nullptr);
        bind(playerTable, sdk::BaseAnimating::m_UpdateClientSideAnimation, &HkUpdateClientSideAnimation, updateAnimation);
        bind(playerTable, sdk::BaseEntity::m_LatchInterpolatedVariables, &HkLatchInterpVars, latchInterpVars);
        bind(playerTable, sdk::BasePlayer::m_CalcView, &HkCalcView, calcView);
        bind(renderableTable, 13, &HkSetupBones, setupBones);
        bind(networkableTable, 7, &HkPostDataUpdate, postDataUpdate);
        bind(networkableTable, 5, &HkDataChanged, dataChanged);
    }
    players.insert(player);
}

void CSPlayer::OnHook(CommonHook&) {
    MutexLock lock(mutex);
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        auto* list = sdk::ClientEntityList::Get();
        auto* entity = list->vtable->getClientEntity(list, i);
        if (entity && entity->IsA<sdk::CSPlayer>(true)) HookEntity(static_cast<sdk::CSPlayer*>(entity));
    }
}

void CSPlayer::OnAddEntity(OnAddEntityCallback& event) {
    MutexLock lock(mutex);
    if (event.entity && event.entity->IsA<sdk::CSPlayer>(true))
        HookEntity(static_cast<sdk::CSPlayer*>(event.entity));
}

void CSPlayer::RestoreTables(sdk::BaseEntity* player) {
    using namespace sdk;
    if (!player || player->vtable != reinterpret_cast<const BaseEntity::VTable*>(playerTable.GetTable())) return;
    player->vtable = reinterpret_cast<const BaseEntity::VTable*>(playerTable.GetOriginalTable());
    player->renderable.vtable = reinterpret_cast<const ClientRenderable::VTable*>(renderableTable.GetOriginalTable());
    player->networkable.vtable = reinterpret_cast<const ClientNetworkable::VTable*>(networkableTable.GetOriginalTable());
}

void CSPlayer::OnRemoveEntity(OnRemoveEntityCallback& event) {
    MutexLock lock(mutex);
    RestoreTables(event.entity);
    players.erase(reinterpret_cast<sdk::CSPlayer*>(event.entity));
}

void CSPlayer::OnUnhook(CommonUnhook&) {
    MutexLock lock(mutex);
    for (auto* player : players) RestoreTables(player);
    players.clear();
}

void __fastcall CSPlayer::HkCalcView(sdk::CSPlayer* player, int, Vector3* origin, EulerAngles* angles,
                                      float* zNear, float* zFar, float* fov) {
    PlayerCalcView event;
    event.player = player;
    event.origin = origin;
    event.angles = angles;
    event.zNear = zNear;
    event.zFar = zFar;
    event.fov = fov;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall CSPlayer::HkDataChanged(sdk::ClientNetworkable* networkable, int, sdk::DataUpdateType type) {
    PlayerOnDataChanged event;
    event.networkable = networkable;
    event.updateType = type;
    GetModuleSystem()->RunCallbacks(event);
}

const EulerAngles* __fastcall CSPlayer::HkEyeAngles(sdk::CSPlayer* player) {
    PlayerEyeAngles event;
    event.player = player;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.angles;
}

Vector3* __fastcall CSPlayer::HkEyePosition(sdk::CSPlayer* player, int, Vector3* output) {
    PlayerEyePosition event;
    event.player = player;
    event.position = output;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.position;
}

void __fastcall CSPlayer::HkLatchInterpVars(sdk::CSPlayer* player, int, int flags) {
    const float saved = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    PlayerLatchInterpVars event;
    event.player = player;
    event.callOriginal = true;
    event.flags = flags;
    GetModuleSystem()->RunCallbacks(event);
    player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime) = saved;
}

void __fastcall CSPlayer::HkPostDataUpdate(sdk::ClientNetworkable* networkable, int, sdk::DataUpdateType type) {
    PlayerPostDataUpdate event;
    event.networkable = networkable;
    event.updateType = type;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall CSPlayer::HkPostThink(sdk::CSPlayer* player) {
    PlayerPostThink event;
    event.player = player;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

bool __fastcall CSPlayer::HkSetupBones(sdk::ClientRenderable* renderable, int, Matrix3x4* output, int count,
                                        unsigned int mask, float time) {
    PlayerSetupBones event;
    event.renderable = renderable;
    event.output = output;
    event.count = count;
    event.mask = mask;
    event.currentTime = time;
    event.result = false;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

bool __fastcall CSPlayer::HkShouldCollide(sdk::CSPlayer* player, int, int group, int contents) {
    if (group == 8) {
        using SolidMaskFn = unsigned int (__thiscall *)(sdk::CSPlayer*);
        auto* methods = reinterpret_cast<const SolidMaskFn*>(player->vtable);
        const auto teamContents = methods[sdk::BaseEntity::m_PhysicsSolidMaskForEntity](player) & 0x1800;
        if (teamContents && teamContents == (contents & 0x1800)) return false;
    }
    auto* collideable = player->vtable->getCollideable(player);
    return collideable->vtable->getCollisionGroup(collideable) != 1 || (contents & 0x04000000) != 0;
}

void __fastcall CSPlayer::HkUpdateClientSideAnimation(sdk::CSPlayer* player) {
    PlayerUpdateAnimation event;
    event.player = player;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

void CSPlayer::OnCalcView(PlayerCalcView& event) {
    calcView(event.player, 0, event.origin, event.angles, event.zNear, event.zFar, event.fov);
}

void CSPlayer::OnDataChanged(PlayerOnDataChanged& event) {
    dataChanged(event.networkable, 0, event.updateType);
}

void CSPlayer::OnEyeAngles(PlayerEyeAngles& event) {
    event.angles = eyeAngles(event.player);
}

void CSPlayer::OnEyePosition(PlayerEyePosition& event) {
    event.position = eyePosition(event.player, 0, event.position);
}

void CSPlayer::OnLatchInterpVars(PlayerLatchInterpVars& event) {
    if (event.callOriginal) latchInterpVars(event.player, 0, event.flags);
}

void CSPlayer::OnPostDataUpdate(PlayerPostDataUpdate& event) {
    postDataUpdate(event.networkable, 0, event.updateType);
}

void CSPlayer::OnPostThink(PlayerPostThink& event) {
    if (event.callOriginal) postThink(static_cast<sdk::CSPlayer*>(event.player));
}

void CSPlayer::OnSetupBones(PlayerSetupBones& event) {
    if (event.callOriginal)
        event.result = setupBones(event.renderable, 0, event.output, event.count, event.mask, event.currentTime);
}

void CSPlayer::OnUpdateClientSideAnimation(PlayerUpdateAnimation& event) {
    if (event.callOriginal) updateAnimation(event.player);
}
}
