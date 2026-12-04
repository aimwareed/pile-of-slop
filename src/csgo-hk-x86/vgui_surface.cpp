#include "effect_events.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include <cstring>
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk::impl {
class VGuiSurface : public hk::VGuiSurface {
public:
    VGuiSurface();
protected:
    static void __fastcall HkDrawSetColor(sdk::VGuiSurface*, int, int, int, int, int);
    static void __fastcall HkLockCursor(sdk::VGuiSurface*);
    void OnDrawSetColor(DrawSetColor&);
    void OnLockCursor(LockCursor&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkLockCursor) lockCursor = nullptr;
    decltype(&HkDrawSetColor) drawSetColor = nullptr;
    aw::hk::InputBase* input = nullptr;
    bool* cursorUnlocked = nullptr;
};

VGuiSurface::VGuiSurface() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VGuiSurface::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VGuiSurface::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VGuiSurface::OnLockCursor);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VGuiSurface::OnDrawSetColor);
}

void __fastcall VGuiSurface::HkDrawSetColor(sdk::VGuiSurface*, int, int red, int green, int blue, int alpha) {
    DrawSetColor event;
    event.red = red;
    event.green = green;
    event.blue = blue;
    event.alpha = alpha;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall VGuiSurface::HkLockCursor(sdk::VGuiSurface*) {
    LockCursor event;
    GetModuleSystem()->RunCallbacks(event);
}

void VGuiSurface::OnDrawSetColor(DrawSetColor& event) {
    drawSetColor(static_cast<sdk::VGuiSurface*>(table.GetInstance()), 0, event.red, event.green, event.blue, event.alpha);
}

void VGuiSurface::OnLockCursor(LockCursor&) {
    if (!cursorUnlocked) {
        // LockCursor starts with cmp byte ptr [absolute address], imm8 on this build.
        const auto* instruction = reinterpret_cast<const unsigned char*>(lockCursor);
        if (instruction[0] != 0x80 || instruction[1] != 0x3d) return;
        std::memcpy(&cursorUnlocked, instruction + 2, sizeof(cursorUnlocked));
        if (!cursorUnlocked) return;
    }
    auto* surface = static_cast<sdk::VGuiSurface*>(table.GetInstance());
    *cursorUnlocked = input->ShouldBlockInput();
    if (*cursorUnlocked) surface->vtable->unlockCursor(surface);
    else lockCursor(surface);
}

void VGuiSurface::OnHook(CommonHook&) {
    input = static_cast<aw::hk::InputBase*>(mgr->FindModuleInternal(TypedObject<aw::hk::InputBase, ModuleBase>::__typedIndex));
    if (!input) ErrorHandler("Generic");
    table.Hook(sdk::VGuiSurface::Get());
    table.HookMethod(67, reinterpret_cast<void*>(&HkLockCursor), reinterpret_cast<void**>(&lockCursor));
    table.HookMethod(15, reinterpret_cast<void*>(&HkDrawSetColor), reinterpret_cast<void**>(&drawSetColor));
}

void VGuiSurface::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::VGuiSurface* ModuleWithFactory<csgo::hk::VGuiSurface>::CreateModule() {
    return new csgo::hk::impl::VGuiSurface();
}
}
