#include "spatial.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/sdk.hpp"
#include <new>
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk::impl {
class SpatialPartition : public hk::SpatialPartition {
public:
    SpatialPartition();
protected:
    static void __fastcall HkSuppressLists(sdk::SpatialPartition*, int, int, bool);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnSuppressLists(SuppressLists&);
private:
    static void* s_inNetUpdateEnd;
    unsigned int field8 = 0;
    aw::hk::VTable table;
    decltype(&HkSuppressLists) suppressLists = nullptr;
};
void* SpatialPartition::s_inNetUpdateEnd;

SpatialPartition::SpatialPartition() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialPartition::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialPartition::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialPartition::OnSuppressLists);
}

void __fastcall SpatialPartition::HkSuppressLists(sdk::SpatialPartition*, int, int lists, bool suppress) {
#ifdef _MSC_VER
    const void* caller = _ReturnAddress();
#else
    const void* caller = __builtin_return_address(0);
#endif
    if (caller == s_inNetUpdateEnd) {
        SuppressLists_NetUpdateEnd update;
        GetModuleSystem()->RunCallbacks(update);
    }
    SuppressLists event;
    event.lists = lists;
    event.suppress = suppress;
    GetModuleSystem()->RunCallbacks(event);
}

void SpatialPartition::OnHook(CommonHook&) {
    s_inNetUpdateEnd = reinterpret_cast<void*>(FindPattern(sdk::clientdll.textStart, sdk::clientdll.textSize,
        {0x5f, 0x5e, 0x5d, 0xc2, 0, 0, 0x8b, 0x4d, 0, 0xe8, 0, 0, 0, 0, 0x83, 0x3d, 0, 0,
         0, 0, 0, 0x75, 0, 0x8b, 0x0d, 0, 0, 0, 0, 0x8b, 0x01, 0xff, 0x50, 0, 0x8b, 0xc8},
        {0xff, 0xff, 0xff, 0xff, 0, 0, 0xff, 0xff, 0, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0, 0,
         0, 0, 0, 0xff, 0, 0xff, 0xff, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff}, true));
    table.Hook(sdk::SpatialPartition::Get());
    table.HookMethod(16, reinterpret_cast<void*>(&HkSuppressLists), reinterpret_cast<void**>(&suppressLists));
}

void SpatialPartition::OnSuppressLists(SuppressLists& event) {
    suppressLists(static_cast<sdk::SpatialPartition*>(table.GetInstance()), 0, event.lists, event.suppress);
}

void SpatialPartition::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::SpatialPartition* ModuleWithFactory<csgo::hk::SpatialPartition>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::SpatialPartition();
}
}
