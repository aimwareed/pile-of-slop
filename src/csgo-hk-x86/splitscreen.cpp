#include "splitscreen.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include <new>

namespace aw::csgo::hk::impl {
namespace {
constexpr unsigned char resolvablePattern[] = {
    0xa1, 0x00, 0x00, 0x00, 0x00, 0xb9, 0x00, 0x00, 0x00, 0x00, 0x6a, 0x00,
    0x68, 0x00, 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00, 0x00, 0xff, 0x50,
    0x00, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x84, 0xc0, 0x0f, 0x84, 0x00, 0x00,
    0x00, 0x00, 0xa1, 0x00, 0x00, 0x00, 0x00, 0xb9, 0x00, 0x00, 0x00, 0x00,
    0x6a, 0x00, 0x68, 0x00, 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00, 0x00,
    0xff, 0x50, 0x00, 0x8b, 0x35, 0x00, 0x00, 0x00, 0x00, 0x83, 0xc6, 0x00,
    0x83, 0xbe, 0x00, 0x00, 0x00, 0x00, 0x00, 0x75, 0x00, 0x80, 0x3d, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x74, 0x00, 0xa1, 0x00, 0x00, 0x00, 0x00, 0xb9,
    0x00, 0x00, 0x00, 0x00, 0x6a, 0x00, 0x6a, 0x00, 0xff, 0x50
};
constexpr unsigned char resolvableMask[] = {
    0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00,
    0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
    0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00,
    0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00,
    0xff, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0x00,
    0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0xff, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff,
    0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0xff
};
static_assert(sizeof(resolvablePattern) == sizeof(resolvableMask));

constexpr unsigned char readPacketsPattern[] = {
    0x85, 0xff, 0x74, 0x00, 0x8b, 0x0d, 0x00, 0x00, 0x00, 0x00, 0x5f, 0x5e,
    0x5b, 0xff, 0x25, 0x00, 0x00, 0x00, 0x00, 0x5e, 0x5b, 0xc3
};
constexpr unsigned char readPacketsMask[] = {
    0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff
};
static_assert(sizeof(readPacketsPattern) == sizeof(readPacketsMask));
}

class SplitScreen : public hk::SplitScreen {
public:
    SplitScreen() {
        auto* system = static_cast<ModuleSystem*>(mgr);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SplitScreen::OnHook);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SplitScreen::OnUnhook);
        system->RegisterCallback(this, 0, CallbackFlags::Default, &SplitScreen::OnSetLocalPlayerIsResolvable);
    }
protected:
    static void __fastcall HkSetLocalPlayerIsResolvable(void*, int, const char*, int, bool);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnSetLocalPlayerIsResolvable(SplitScreenSetLocalPlayerIsResolvable&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkSetLocalPlayerIsResolvable) originalResolvable = nullptr;
    void* replacementReturn = nullptr;
    void* checkedReturn = nullptr;
};

void __fastcall SplitScreen::HkSetLocalPlayerIsResolvable(void*, int, const char* context, int line,
                                                           bool resolvable) {
    SplitScreenSetLocalPlayerIsResolvable event;
    event.context = context;
    event.line = line;
    event.resolvable = resolvable;
#ifdef _MSC_VER
    event.callerStack = static_cast<void**>(_AddressOfReturnAddress());
#else
    event.callerStack = static_cast<void**>(__builtin_frame_address(0)) + 1;
#endif
    GetModuleSystem()->RunCallbacks(event);
}

void SplitScreen::OnHook(CommonHook&) {
    const auto target = FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize,
                                    resolvablePattern, resolvableMask,
                                    static_cast<unsigned int>(sizeof(resolvablePattern)), true);
    replacementReturn = reinterpret_cast<void*>(FindPattern(
        target, 4096, readPacketsPattern, readPacketsMask,
        static_cast<unsigned int>(sizeof(readPacketsPattern)), true));
    checkedReturn = reinterpret_cast<void*>(target + 25);
    table.Hook(*reinterpret_cast<void**>(target + 1));
    table.HookMethod(15, reinterpret_cast<void*>(&HkSetLocalPlayerIsResolvable),
                     reinterpret_cast<void**>(&originalResolvable));
}

void SplitScreen::OnSetLocalPlayerIsResolvable(SplitScreenSetLocalPlayerIsResolvable& event) {
    originalResolvable(table.GetInstance(), 0, event.context, event.line, event.resolvable);
    if (!event.callerStack || *event.callerStack != checkedReturn) return;
    ReadPackets readPackets;
    GetModuleSystem()->RunCallbacks(readPackets);
    if (readPackets.skip) *event.callerStack = replacementReturn;
}

void SplitScreen::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(SplitScreen) == 36 && sizeof(SplitScreenSetLocalPlayerIsResolvable) == 20);
#endif
}

namespace aw {
template<> csgo::hk::SplitScreen* ModuleWithFactory<csgo::hk::SplitScreen>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::SplitScreen();
}
}
