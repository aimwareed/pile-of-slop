#pragma once
#include "common_ui.hpp"
#include "../aw-hk-x86/win32input.hpp"

namespace aw::gfx { class RenderContext; class RenderResources; class RenderSystem; }
namespace aw::lua { class Context; }
namespace aw::csgo::hk { class D3D9Device; class CSPlayer; }
namespace aw::csgo::mod {
class GameInput : public aw::hk::Win32Input {
public:
    GameInput();
    bool IsFiltered() override;
    void OnEndFrame(gfx::RenderFinish& frame) override;
private:
    aw::ui::Context* context;
    bool filterCached = false, filtered = false;
};
class CommonInput : public Module<CommonInput> {
public:
    CommonInput();
    void OnInit(CommonInit&);
};
class CommonRender : public Module<CommonRender> {
public:
    virtual float GetRenderTime() = 0;
    virtual float GetPresentTime() = 0;
};
class CommonLua : public Module<CommonLua> {
public:
    virtual unsigned int GetDrawModelCallbacks(bool, bool, bool, bool) = 0;
};

extern gfx::RenderSystem* g_renderSystem;
extern gfx::RenderContext* g_renderContext;
extern gfx::RenderResources* g_renderResources;
extern GameInput* g_gameInput;
extern aw::hk::InputBase* g_input;
extern aw::lua::Context* g_lua;
extern CommonInput* g_commonInput;
extern CommonRender* g_commonRender;
extern hk::D3D9Device* g_d3d9DeviceHook;
extern hk::CSPlayer* g_csplayerHook;
extern CommonUI* g_commonUI;
extern CommonLua* g_commonLua;
void RegisterCommonModules(ModuleMgr* manager);
}
namespace aw {
template<> csgo::mod::CommonRender* ModuleWithFactory<csgo::mod::CommonRender>::CreateModule();
template<> csgo::mod::CommonLua* ModuleWithFactory<csgo::mod::CommonLua>::CreateModule();
}
