#include "effect_events.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk::impl {
class Panel : public hk::Panel {
public:
    Panel();
protected:
    static void __fastcall HkPaintTraverse(sdk::Panel*, int, int, bool, bool);
    void OnPaintTraverse(PaintTraverse&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkPaintTraverse) paintTraverse = nullptr;
};

Panel::Panel() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Panel::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Panel::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Panel::OnPaintTraverse);
}

void __fastcall Panel::HkPaintTraverse(sdk::Panel* panel, int, int id, bool forceRepaint, bool allowForce) {
    PaintTraverse event;
    event.callOriginal = true;
    event.panel = panel;
    event.id = id;
    event.forceRepaint = forceRepaint;
    event.allowForce = allowForce;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
}

void Panel::OnPaintTraverse(PaintTraverse& event) {
    if (event.callOriginal)
        paintTraverse(static_cast<sdk::Panel*>(table.GetInstance()), 0, event.id, event.forceRepaint, event.allowForce);
}

void Panel::OnHook(CommonHook&) {
    table.Hook(sdk::Panel::Get());
    table.HookMethod(41, reinterpret_cast<void*>(&HkPaintTraverse), reinterpret_cast<void**>(&paintTraverse));
}

void Panel::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::Panel* ModuleWithFactory<csgo::hk::Panel>::CreateModule() {
    return new csgo::hk::impl::Panel();
}
}
