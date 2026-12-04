#include "gamemovement.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"
#include "../csgo-sdk-x86/interface.hpp"

namespace aw::csgo::hk::impl {
class GameMovement : public hk::GameMovement {
public:
    GameMovement();
protected:
    static bool __fastcall HkPlayerHeadCollisionUnknown(void*);
    static void __fastcall HkPlayerMove(void*);
    void OnPlayerMove(PlayerMove&);
    void OnPlayerHeadCollisionUnknown(PlayerHeadCollisionUnknown&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkPlayerHeadCollisionUnknown) headCollision = nullptr;
    decltype(&HkPlayerMove) playerMove = nullptr;
};

GameMovement::GameMovement() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameMovement::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameMovement::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameMovement::OnPlayerHeadCollisionUnknown);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameMovement::OnPlayerMove);
}

bool __fastcall GameMovement::HkPlayerHeadCollisionUnknown(void*) {
    PlayerHeadCollisionUnknown event;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

void __fastcall GameMovement::HkPlayerMove(void*) {
    PlayerMove event;
    GetModuleSystem()->RunCallbacks(event);
}

void GameMovement::OnPlayerHeadCollisionUnknown(PlayerHeadCollisionUnknown& event) {
    event.result = headCollision(table.GetInstance());
}

void GameMovement::OnPlayerMove(PlayerMove&) {
    auto* movement = static_cast<sdk::GameMovement*>(table.GetInstance());
    playerMove(movement);
    auto* player = movement->player;
    const auto* move = movement->move;
    auto* rules = sdk::CSGameRules::Get();
    const auto& view = *rules->vtable->getViewVectors(rules);
    if (player && player->GetTeamNumber() == 1 && player->Property<int>(sdk::BasePlayer::__prop_GetObserverMode) == 3)
        player->Property<Vector3>(sdk::BasePlayer::__prop_GetViewOffset) = view.view;

    if (player->IsAlive()) {
        auto& offset = player->Property<Vector3>(sdk::BasePlayer::__prop_GetViewOffset);
        const bool ducking = player->Property<bool>(sdk::BasePlayer::__prop_IsDucking);
        const bool ducked = player->Property<bool>(sdk::BasePlayer::__prop_IsDucked);
        if (!(player->Property<int>(sdk::BasePlayer::__prop_GetFlags) & 2) && !ducking && !ducked) {
            offset = view.view;
        } else if (player->Property<bool>(sdk::CSPlayer::m_duckUntilOnGround)) {
            auto eye = [&](float Vector3::*axis) {
                return view.view.*axis - ((view.hullMax.*axis - view.hullMin.*axis) -
                                          (view.duckHullMax.*axis - view.duckHullMin.*axis));
            };
            offset = {eye(&Vector3::x), eye(&Vector3::y), eye(&Vector3::z)};
        } else if (ducked && !ducking) {
            offset = view.duckView;
        }
    }
    auto& moved = player->Property<bool>(sdk::CSPlayer::__prop_GetHasMovedSinceSpawn);
    if (!moved && move->velocity.Length2D() != 0.0f) moved = true;
}

void GameMovement::OnHook(CommonHook&) {
    table.Hook(sdk::GameMovement::Get());
    table.HookMethod(17, reinterpret_cast<void*>(&HkPlayerMove), reinterpret_cast<void**>(&playerMove));
    table.HookMethod(61, reinterpret_cast<void*>(&HkPlayerHeadCollisionUnknown), reinterpret_cast<void**>(&headCollision));
}

void GameMovement::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::GameMovement* ModuleWithFactory<csgo::hk::GameMovement>::CreateModule() {
    return new csgo::hk::impl::GameMovement();
}
}
