#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-hk-x86/effect_events.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class EffectRemoval : public Module<EffectRemoval> {};
namespace impl {
class EffectRemoval : public mod::EffectRemoval {
public:
    EffectRemoval();
protected:
    bool IsScopeRemoval();
    void OnCalcView(hk::PlayerCalcView&);
    void OnDrawSetColor(hk::DrawSetColor&);
    void OnDrawWorldLists(hk::DrawWorldLists&);
    void OnFlashDuration(hk::FlashDuration&);
    void OnGetViewModelFOV(hk::GetViewModelFOV&);
    void OnInPrediction(hk::InPrediction&);
    void OnPaintTraverse(hk::PaintTraverse&);
    void OnRenderFrame(gfx::RenderFrame&);
    void OnRenderStartPre(hk::OnRenderStart&);
    void OnRenderStartPost(hk::OnRenderStart&);
    void OnRenderViewPost(hk::RenderView&);
    void OnShouldDrawFog(hk::ShouldDrawFog&);
    void OnSmokeEffectTickBegin(hk::SmokeEffectTickBegin&);
private:
    std::byte fields8[16]{};
    int savedFov = 90, savedZoomLevel = 0;
    bool savedScoped = false;
};
}
}
namespace aw {
template<> csgo::mod::EffectRemoval* ModuleWithFactory<csgo::mod::EffectRemoval>::CreateModule();
}
