#include "gameevent.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/interface.hpp"

namespace aw::csgo::hk::impl {
class GameEventManager : public hk::GameEventManager, public sdk::GameEventListener2 {
public:
    GameEventManager();
    void AllowListener(std::string_view name) override;
protected:
    void FireGameEvent(sdk::GameEvent*) override;
    static bool __fastcall HkFireEventClientSide(sdk::GameEventManager*, int, sdk::GameEvent*);
    void OnFireEventClientSide(GameEventClientSide&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field12 = 0;
    decltype(&HkFireEventClientSide) fireClientSide = nullptr;
    aw::hk::VTable table;
};

GameEventManager::GameEventManager() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameEventManager::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameEventManager::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameEventManager::OnFireEventClientSide);
}

void GameEventManager::AllowListener(std::string_view name) {
    auto* manager = sdk::GameEventManager::Get();
    manager->vtable->addListener(manager, this, name.data(), false);
}

void GameEventManager::FireGameEvent(sdk::GameEvent* event) {
    GameEvent callback;
    callback.nameHash = Crc32Str(event->GetName());
    callback.event = event;
    GetModuleSystem()->RunCallbacks(callback);
}

bool __fastcall GameEventManager::HkFireEventClientSide(sdk::GameEventManager* manager, int, sdk::GameEvent* event) {
    GameEventClientSide callback;
    callback.manager = manager;
    callback.event = event;
    callback.nameHash = Crc32Str(event->GetName());
    GetModuleSystem()->RunCallbacks(callback);
    return callback.result;
}

void GameEventManager::OnFireEventClientSide(GameEventClientSide& callback) {
    callback.result = fireClientSide(callback.manager, 0, callback.event);
}

void GameEventManager::OnHook(CommonHook&) {
    table.Hook(sdk::GameEventManager::Get());
    table.HookMethod(9, reinterpret_cast<void*>(&HkFireEventClientSide), reinterpret_cast<void**>(&fireClientSide));
    for (auto name : {"player_hurt", "round_start", "round_end", "bullet_impact", "item_purchase",
                      "game_newmap", "weapon_fire", "item_equip", "decoy_started"})
        AllowListener(name);
}

void GameEventManager::OnUnhook(CommonUnhook&) {
    auto* manager = sdk::GameEventManager::Get();
    manager->vtable->removeListener(manager, this);
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::GameEventManager* ModuleWithFactory<csgo::hk::GameEventManager>::CreateModule() {
    return new csgo::hk::impl::GameEventManager();
}
}
