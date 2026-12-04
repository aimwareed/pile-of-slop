#include "prediction_events.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/usercmd.hpp"
#include "../csgo-sdk-x86/view.hpp"
#include <new>

namespace aw::csgo::hk::impl {
class Input : public hk::Input {
public:
    Input();
protected:
    static sdk::UserCmd* __fastcall HkGetUserCmd(sdk::Input*, int, int, int);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    int field8 = 0;
    aw::hk::VTable table;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(Input) == 24);
#endif

Input::Input() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Input::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Input::OnUnhook);
}

sdk::UserCmd* __fastcall Input::HkGetUserCmd(sdk::Input* input, int, int, int sequence) {
    auto* commands = *reinterpret_cast<sdk::UserCmd**>(reinterpret_cast<std::byte*>(input) + sdk::Input::m_pCommands);
    auto* candidate = &commands[sequence % 150];
    GetUserCmd event;
    event.commandNumber = sequence;
    event.command = candidate;
    GetModuleSystem()->RunCallbacks(event);
    return candidate->commandNumber == sequence ? candidate : nullptr;
}

void Input::OnHook(CommonHook&) {
    table.Hook(sdk::Input::s_input);
    table.HookMethod(8, reinterpret_cast<void*>(&HkGetUserCmd), nullptr);
}

void Input::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::Input* ModuleWithFactory<csgo::hk::Input>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::Input();
}
}
