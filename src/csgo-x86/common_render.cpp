#include "common_modules.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../csgo-hk-x86/view_events.hpp"
#include "../csgo-sdk-x86/gamewindow.hpp"

extern "C" __declspec(dllimport) long __stdcall NtQueryInformationProcess(
    void*, int, void*, unsigned long, unsigned long*);

namespace aw::csgo::mod {
hk::D3D9Device* g_d3d9DeviceHook;

namespace impl {
class CommonRender : public mod::CommonRender {
public:
    CommonRender();
    float GetRenderTime() override;
    float GetPresentTime() override;
private:
    void OnInit(CommonInit&);
    void OnFrameEnd(hk::FrameEnd&);
    int field8 = 0;
    float renderTime = 0;
};

CommonRender::CommonRender() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1000000, CallbackFlags::Default, &CommonRender::OnInit);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &CommonRender::OnFrameEnd);
}

void CommonRender::OnInit(CommonInit&) {
    g_renderContext->SetWindow(sdk::GetGameWindow());
}

void CommonRender::OnFrameEnd(hk::FrameEnd&) {
    PerfTimer timer;
    g_renderSystem->Render();
    renderTime = static_cast<float>(timer.GetElapsedSeconds());

    // that's a fucking antidebug 😭
    // int debugPort = 0;
    // unsigned long returned = 0;
    // constexpr int processDebugPort = 7;
    // const long status = NtQueryInformationProcess(
    //     reinterpret_cast<void*>(-1), processDebugPort, &debugPort, sizeof(debugPort), &returned);
    // if (status >= 0 && debugPort != 0) reinterpret_cast<void (*)()>(0)();
}

float CommonRender::GetRenderTime() { return renderTime; }
float CommonRender::GetPresentTime() { return g_d3d9DeviceHook->GetFrameTime(); }
}
}

namespace aw {
template<> csgo::mod::CommonRender* ModuleWithFactory<csgo::mod::CommonRender>::CreateModule() {
    return new csgo::mod::impl::CommonRender();
}
}
