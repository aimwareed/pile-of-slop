#include "demoplayer.hpp"
#include "../aw-hk-x86/vtable.hpp"
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk::impl {
class DemoPlayer : public hk::DemoPlayer {
public:
    DemoPlayer();
protected:
    static sdk::DemoPlaybackParameters* __fastcall HkGetDemoPlaybackParameters(sdk::DemoPlayer*, int);
    static void* __fastcall HkReadPacket(sdk::DemoPlayer*, int);
    void OnGetDemoPlaybackParameters(GetDemoPlaybackParameters&);
    void OnReadPacket(ReadPacket&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkGetDemoPlaybackParameters) getParameters = nullptr;
    decltype(&HkReadPacket) readPacket = nullptr;
};

DemoPlayer::DemoPlayer() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &DemoPlayer::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &DemoPlayer::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &DemoPlayer::OnGetDemoPlaybackParameters);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &DemoPlayer::OnReadPacket);
}

sdk::DemoPlaybackParameters* __fastcall DemoPlayer::HkGetDemoPlaybackParameters(sdk::DemoPlayer* player, int) {
    GetDemoPlaybackParameters event;
    event.player = player;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.parameters;
}

void* __fastcall DemoPlayer::HkReadPacket(sdk::DemoPlayer* player, int) {
    ReadPacket event;
    event.player = player;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.packet;
}

void DemoPlayer::OnGetDemoPlaybackParameters(GetDemoPlaybackParameters& event) {
    event.parameters = getParameters(static_cast<sdk::DemoPlayer*>(table.GetInstance()), 0);
}

void DemoPlayer::OnReadPacket(ReadPacket& event) {
    event.packet = readPacket(static_cast<sdk::DemoPlayer*>(table.GetInstance()), 0);
}

void DemoPlayer::OnHook(CommonHook&) {
    sdk::GetDemoPlayer();
    table.Hook(sdk::GetDemoPlayer());
    table.HookMethod(17, reinterpret_cast<void*>(&HkReadPacket), reinterpret_cast<void**>(&readPacket));
    table.HookMethod(19, reinterpret_cast<void*>(&HkGetDemoPlaybackParameters), reinterpret_cast<void**>(&getParameters));
}

void DemoPlayer::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::DemoPlayer* ModuleWithFactory<csgo::hk::DemoPlayer>::CreateModule() {
    return new csgo::hk::impl::DemoPlayer();
}
}
