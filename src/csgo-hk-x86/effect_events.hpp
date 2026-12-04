#pragma once
#include "view_events.hpp"
#include "weapon_events.hpp"

namespace aw::csgo::sdk { class Panel; class Prediction; class ViewRender; }
namespace aw::csgo::hk {
class Panel : public Module<Panel> {};
class VGuiSurface : public Module<VGuiSurface> {};
struct LockCursor : TypedObject<LockCursor, CallbackVars> {};
struct GetViewModelFOV : TypedObject<GetViewModelFOV, CallbackVars> {
    bool callOriginal;
    float fov;
};
struct ShouldDrawFog : TypedObject<ShouldDrawFog, CallbackVars> {
    bool callOriginal, result;
};
struct OnRenderStart : TypedObject<OnRenderStart, CallbackVars> {
    sdk::ViewRender* renderer;
    bool callOriginal;
};
struct RenderView : TypedObject<RenderView, CallbackVars> {
    sdk::ViewSetup* view;
    sdk::ViewSetup* hudView;
    int clearFlags, drawFlags;
};
struct DrawSetColor : TypedObject<DrawSetColor, CallbackVars> {
    int red, green, blue, alpha;
    const void* caller;
};
struct PaintTraverse : TypedObject<PaintTraverse, CallbackVars> {
    bool callOriginal;
    sdk::Panel* panel;
    unsigned int id;
    bool forceRepaint, allowForce;
    const void* caller;
};
struct InPrediction : TypedObject<InPrediction, CallbackVars> {
    bool result;
    sdk::Prediction* prediction;
    sdk::BasePlayer* player;
    EulerAngles* angles;
    const void* const* callerStack;
};
struct FlashDuration : TypedObject<FlashDuration, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::CSPlayer* player;
    float* output;
};
struct SmokeEffectTickBegin : TypedObject<SmokeEffectTickBegin, CallbackVars> {
    bool callOriginal;
    sdk::RecvProxyData* data;
    sdk::BaseEntity* projectile;
    int* output;
};
}

namespace aw {
template<> csgo::hk::Panel* ModuleWithFactory<csgo::hk::Panel>::CreateModule();
template<> csgo::hk::VGuiSurface* ModuleWithFactory<csgo::hk::VGuiSurface>::CreateModule();
}
