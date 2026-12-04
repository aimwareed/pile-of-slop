#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-x86/draw_chams_model.hpp"

namespace aw::csgo::lua {
class ClsDrawModelContext : public aw::lua::Class<ClsDrawModelContext, mod::DrawChamsModel, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    void GetEntity(mod::DrawChamsModel* model, aw::lua::State& state);
    void ForcedMaterialOverride(mod::DrawChamsModel* model, aw::lua::State& state);
    void DrawExtraPass(mod::DrawChamsModel* model, aw::lua::State& state);
    void SetDrawOriginal(mod::DrawChamsModel* model, aw::lua::State& state);
    sdk::StudioRender* studio;
    hk::StudioRender* renderer;
};
}
