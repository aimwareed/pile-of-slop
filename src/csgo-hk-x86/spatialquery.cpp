#include "spatial.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <new>
#ifdef _MSC_VER
#include <intrin.h>
#endif

namespace aw::csgo::hk::impl {
class SpatialQuery : public hk::SpatialQuery {
public:
    SpatialQuery();
protected:
    static int __fastcall HkListLeavesInBox(void*, int, const Vector3&, const Vector3&,
                                           unsigned short*, int, sdk::RenderableInfo*);
    static int HkListLeavesInBoxGate();
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnListLeavesInBox(ListLeavesInBox&);
private:
    unsigned int field8 = 0;
    aw::hk::VTable table;
    int (__thiscall *listLeaves)(void*, const Vector3&, const Vector3&, unsigned short*, int) = nullptr;
};

SpatialQuery::SpatialQuery() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialQuery::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialQuery::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SpatialQuery::OnListLeavesInBox);
}

int __fastcall SpatialQuery::HkListLeavesInBox(void*, int, const Vector3& mins, const Vector3& maxs,
                                               unsigned short* leaves, int capacity, sdk::RenderableInfo* info) {
    ListLeavesInBox event;
#ifdef _MSC_VER
    event.callerStack = static_cast<const void* const*>(_AddressOfReturnAddress());
#else
    event.callerStack = static_cast<const void* const*>(__builtin_frame_address(0)) + 1;
#endif
    event.mins = mins;
    event.maxs = maxs;
    event.leaves = leaves;
    event.capacity = capacity;
    event.info = info;
    event.callOriginal = true;
    GetModuleSystem()->RunCallbacks(event);
    return event.count;
}

// The engine supplies the renderable in EBX in addition to the four stack arguments.
#if defined(_MSC_VER) && !defined(__clang__)
__declspec(naked)
#else
__attribute__((naked))
#endif
int SpatialQuery::HkListLeavesInBoxGate() {
#ifdef _MSC_VER
    __asm {
        push ebx
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        call HkListLeavesInBox
        ret 16
    }
#else
    __asm__ volatile("pushl %%ebx\n\tpushl 20(%%esp)\n\tpushl 20(%%esp)\n\t"
                     "pushl 20(%%esp)\n\tpushl 20(%%esp)\n\tcall %c0\n\tret $16"
                     : : "i" (&HkListLeavesInBox));
#endif
}

void SpatialQuery::OnHook(CommonHook&) {
    auto* engine = sdk::EngineClient::Get();
    table.Hook(engine->vtable->getBSPTreeQuery(engine));
    table.HookMethod(6, reinterpret_cast<void*>(&HkListLeavesInBoxGate), reinterpret_cast<void**>(&listLeaves));
}

void SpatialQuery::OnListLeavesInBox(ListLeavesInBox& event) {
    if (event.callOriginal)
        event.count = listLeaves(table.GetInstance(), event.mins, event.maxs, event.leaves, event.capacity);
}

void SpatialQuery::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::SpatialQuery* ModuleWithFactory<csgo::hk::SpatialQuery>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::SpatialQuery();
}
}
