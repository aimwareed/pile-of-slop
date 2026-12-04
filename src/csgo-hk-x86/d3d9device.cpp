#include "view_events.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-core-x86/thread.hpp"
#include "../aw-gfx-x86/d3d9_resources.hpp"
#include "../aw-gfx-x86/d3d9_thread.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-x86/common_ui.hpp"
#include <atomic>
#include <cstdint>
#include <cstring>
#include <new>
#ifdef _MSC_VER
#include <intrin.h>
#endif

struct _D3DPRESENT_PARAMETERS_;

namespace aw::csgo::hk::impl {
struct D3D9EndScene : TypedObject<D3D9EndScene, CallbackVars> {
    IDirect3DDevice9* device;
    long result;
    const void* caller;
};
struct D3D9Reset : TypedObject<D3D9Reset, CallbackVars> {
    IDirect3DDevice9* device;
    _D3DPRESENT_PARAMETERS_* parameters;
    long result;
};

class D3D9Device : public hk::D3D9Device {
public:
    D3D9Device();
    float GetFrameTime() override;
protected:
    static long __stdcall HkEndScene(IDirect3DDevice9*);
    static long __stdcall HkReset(IDirect3DDevice9*, _D3DPRESENT_PARAMETERS_*);
    void OnInit(CommonInit&);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnEndScene(D3D9EndScene&);
    void OnReset(D3D9Reset&);
private:
    IDirect3DDevice9* volatile* LocateDeviceSlot();
    bool ShouldPresent(const D3D9EndScene& event) const;
    unsigned int fields8[2]{};
    gfx::RenderSystem* renderer;
    gfx::D3D9Thread* thread;
    gfx::D3D9Resources* resources;
    aw::hk::VTable table;
    std::atomic<int> shutdownState{0};
    IDirect3DDevice9* device = nullptr;
    decltype(&HkEndScene) endScene = nullptr;
    decltype(&HkReset) reset = nullptr;
    ProcessModuleInfo renderModule, overlayModule;
    float frameTime = 0;
};

D3D9Device::D3D9Device() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -10000, CallbackFlags::Default, &D3D9Device::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &D3D9Device::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &D3D9Device::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &D3D9Device::OnEndScene);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &D3D9Device::OnReset);
    renderer = GetModuleMgr()->FindOrCreateModule<gfx::RenderSystem>();
    thread = GetModuleMgr()->FindOrCreateModule<gfx::D3D9Thread>();
    resources = GetModuleMgr()->FindOrCreateModule<gfx::D3D9Resources>();
}

float D3D9Device::GetFrameTime() {
    return frameTime;
}

void D3D9Device::OnInit(CommonInit&) {
    renderModule.Init(Crc32Str("shaderapidx9.dll"), true, true);
    overlayModule.Init(Crc32Str("gameoverlayrenderer.dll"), true, true);

    auto* slot = LocateDeviceSlot();
    IDirect3DDevice9* ready;
    while (!(ready = *slot)) ThreadSleep(100);
    device = ready;
    thread->AttachDevice(device);
    resources->AttachDevice(device);
}

IDirect3DDevice9* volatile* D3D9Device::LocateDeviceSlot() {
    const auto match = FindPattern(renderModule.textStart, renderModule.textSize,
        {0xb9, 0x00, 0x00, 0x00, 0x00, 0xff, 0x70, 0x14, 0x8d, 0x44, 0x24, 0x34, 0x50},
        {0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}, true);
    // The immediate operand of the first instruction points to the device slot.
    std::uint32_t slot;
    std::memcpy(&slot, reinterpret_cast<const void*>(match + 1), sizeof(slot));
    return reinterpret_cast<IDirect3DDevice9* volatile*>(static_cast<std::uintptr_t>(slot));
}

void D3D9Device::OnHook(CommonHook&) {
    shutdownState.exchange(0);
    table.Hook(device);
    table.HookMethod(16, reinterpret_cast<void*>(&HkReset), reinterpret_cast<void**>(&reset));
    table.HookMethod(42, reinterpret_cast<void*>(&HkEndScene), reinterpret_cast<void**>(&endScene));
}

long __stdcall D3D9Device::HkEndScene(IDirect3DDevice9* device) {
    D3D9EndScene event;
    event.device = device;
#ifdef _MSC_VER
    event.caller = _ReturnAddress();
#else
    event.caller = __builtin_return_address(0);
#endif
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

long __stdcall D3D9Device::HkReset(IDirect3DDevice9* device, _D3DPRESENT_PARAMETERS_* parameters) {
    D3D9Reset event;
    event.device = device;
    event.parameters = parameters;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

void D3D9Device::OnReset(D3D9Reset& event) {
    renderer->Free();
    event.result = reset(event.device, event.parameters);
}

void D3D9Device::OnUnhook(CommonUnhook&) {
    shutdownState.exchange(1);
}

bool D3D9Device::ShouldPresent(const D3D9EndScene& event) const {
    const auto& callerModule = mod::g_menuVisualsOther->antiObs->GetValue() ? overlayModule : renderModule;
    const auto caller = static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(event.caller));
    return callerModule.IsAddressValid(caller);
}

void D3D9Device::OnEndScene(D3D9EndScene& event) {
    if (shutdownState.load() != 0) {
        if (shutdownState.load() == 1) {
            renderer->Free();
            table.Unhook();
            shutdownState.exchange(2);
        }
    } else if (ShouldPresent(event)) {
        PerfTimer timer;
        renderer->Present();
        frameTime = static_cast<float>(timer.GetElapsedSeconds());
    }
    event.result = endScene(event.device);
}

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(D3D9Device) == 124);
#endif
}

namespace aw {
template<> csgo::hk::D3D9Device* ModuleWithFactory<csgo::hk::D3D9Device>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::D3D9Device();
}
}
