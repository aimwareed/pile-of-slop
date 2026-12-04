#include "common_modules.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-lua-x86/context.hpp"

namespace aw {
template<> hk::InputBase* ModuleWithFactory<hk::InputBase>::CreateModule() {
    return new csgo::mod::GameInput();
}
}

namespace aw::csgo::mod {
gfx::RenderSystem* g_renderSystem;
gfx::RenderContext* g_renderContext;
gfx::RenderResources* g_renderResources;
GameInput* g_gameInput;
aw::hk::InputBase* g_input;
aw::ui::Context* g_ui;
aw::lua::Context* g_lua;
CommonInput* g_commonInput;
CommonRender* g_commonRender;
CommonUI* g_commonUI;
CommonLua* g_commonLua;

GameInput::GameInput() : context(GetModuleMgr()->FindOrCreateModule<aw::ui::Context>()) {}

void RegisterCommonModules(ModuleMgr* manager) {
    g_renderSystem = manager->RegisterModule<gfx::RenderSystem>();
    g_renderContext = manager->RegisterModule<gfx::RenderContext>();
    g_renderResources = manager->RegisterModule<gfx::RenderResources>();
    g_gameInput = manager->RegisterModule<GameInput>();
    g_input = g_gameInput;
    g_ui = manager->RegisterModule<aw::ui::Context>();
    g_lua = manager->RegisterModule<aw::lua::Context>();
    g_commonInput = manager->RegisterModule<CommonInput>();
    g_commonRender = manager->RegisterModule<CommonRender>();
    g_commonUI = manager->RegisterModule<CommonUI>();
    g_commonLua = manager->RegisterModule<CommonLua>();
}
}
