#include "view_events.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"

namespace aw::csgo::hk::impl {
class GameRules : public hk::GameRules {
public:
    GameRules();
protected:
    static bool __fastcall HkAllowThirdPersonCamera(sdk::CSGameRules*, int);
    void OnAllowThirdPersonCamera(AllowThirdPersonCamera&);
    void OnFrameEnd(FrameEnd&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkAllowThirdPersonCamera) allowThirdPerson = nullptr;
};

GameRules::GameRules() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameRules::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameRules::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameRules::OnFrameEnd);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &GameRules::OnAllowThirdPersonCamera);
}

bool __fastcall GameRules::HkAllowThirdPersonCamera(sdk::CSGameRules*, int) {
    AllowThirdPersonCamera event;
    event.callOriginal = true;
    event.allowed = false;
    GetModuleSystem()->RunCallbacks(event);
    return event.allowed;
}

void GameRules::OnAllowThirdPersonCamera(AllowThirdPersonCamera& event) {
    if (event.callOriginal) event.allowed = allowThirdPerson(static_cast<sdk::CSGameRules*>(table.GetInstance()), 0);
}

void GameRules::OnFrameEnd(FrameEnd&) {
    auto* rules = sdk::CSGameRules::Get();
    if (!rules || reinterpret_cast<void*>(rules->vtable->allowThirdPersonCamera) ==
                  reinterpret_cast<void*>(&HkAllowThirdPersonCamera)) return;
    table.Unhook(true);
    table.Hook(rules);
    table.HookMethod(41, reinterpret_cast<void*>(&HkAllowThirdPersonCamera), reinterpret_cast<void**>(&allowThirdPerson));
}

void GameRules::OnHook(CommonHook&) {}

void GameRules::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::GameRules* ModuleWithFactory<csgo::hk::GameRules>::CreateModule() {
    return new csgo::hk::impl::GameRules();
}
}
