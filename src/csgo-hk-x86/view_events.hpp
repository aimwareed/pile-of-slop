#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/view.hpp"

namespace aw::csgo::sdk { class CSPlayer; class MatRenderContext; class WorldRenderList; class ViewRender; }
namespace aw::csgo::hk {
struct FrameEnd : TypedObject<FrameEnd, CallbackVars> {};
struct EngineFrame : TypedObject<EngineFrame, CallbackVars> { bool callOriginal; };
class Engine : public Module<Engine> {};
class Render : public Module<Render> {};
class D3D9Device : public Module<D3D9Device> {
public:
    virtual float GetFrameTime() = 0;
};
class GameRules : public Module<GameRules> {};
class ViewRender : public Module<ViewRender> {
public:
    using RenderViewFn = void (__fastcall *)(sdk::ViewRender*, int, sdk::ViewSetup&, sdk::ViewSetup&, int, int);
    virtual RenderViewFn GetOrgRenderView() = 0;
};
struct DrawWorldLists : TypedObject<DrawWorldLists, CallbackVars> {
    sdk::MatRenderContext* context;
    sdk::WorldRenderList* list;
    unsigned int flags;
    float waterZAdjust;
};
struct PlayerCalcView : TypedObject<PlayerCalcView, CallbackVars> {
    sdk::CSPlayer* player;
    Vector3* origin;
    EulerAngles* angles;
    float *zNear, *zFar, *fov;
};
struct OverrideView : TypedObject<OverrideView, CallbackVars> { sdk::ViewSetup* view; };
struct PostViewDrawScene : TypedObject<PostViewDrawScene, CallbackVars> { sdk::ViewSetup* view; };
struct AllowThirdPersonCamera : TypedObject<AllowThirdPersonCamera, CallbackVars> { bool callOriginal, allowed; };
}
namespace aw {
template<> csgo::hk::D3D9Device* ModuleWithFactory<csgo::hk::D3D9Device>::CreateModule();
template<> csgo::hk::Engine* ModuleWithFactory<csgo::hk::Engine>::CreateModule();
template<> csgo::hk::Render* ModuleWithFactory<csgo::hk::Render>::CreateModule();
template<> csgo::hk::GameRules* ModuleWithFactory<csgo::hk::GameRules>::CreateModule();
template<> csgo::hk::ViewRender* ModuleWithFactory<csgo::hk::ViewRender>::CreateModule();
}
