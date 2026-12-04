#include "view_events.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"

namespace aw::csgo::hk::impl {
class Engine : public hk::Engine {
public:
    Engine();
protected:
    static void __fastcall HkEngineFrame(sdk::Engine*, int);
    void OnEngineFrame(EngineFrame&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkEngineFrame) engineFrame = nullptr;
};

Engine::Engine() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Engine::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Engine::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Engine::OnEngineFrame);
}

void __fastcall Engine::HkEngineFrame(sdk::Engine*, int) {
    EngineFrame event;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
}

void Engine::OnEngineFrame(EngineFrame& event) {
    if (event.callOriginal) engineFrame(static_cast<sdk::Engine*>(table.GetInstance()), 0);
}

void Engine::OnHook(CommonHook&) {
    table.Hook(sdk::GetEngine());
    table.HookMethod(5, reinterpret_cast<void*>(&HkEngineFrame), reinterpret_cast<void**>(&engineFrame));
}

void Engine::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::Engine* ModuleWithFactory<csgo::hk::Engine>::CreateModule() {
    return new csgo::hk::impl::Engine();
}
}
