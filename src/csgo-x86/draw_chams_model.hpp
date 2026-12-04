#pragma once
#include "../csgo-hk-x86/drawmodel.hpp"

#include "../aw-core-x86/callback.hpp"
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::sdk { class BaseEntity; }
namespace aw::csgo::ui { class VisualsChamsBuilder; }
namespace aw::csgo::mod {
class ModelChams : public Module<ModelChams> {
public:
    virtual bool ShouldChams(sdk::BaseEntity*) = 0;
    virtual bool IsRenderingAllowed(hk::DrawModelVars*) = 0;
};
extern ModelChams* g_modelChams;
struct DrawChamsModel : Callback<DrawChamsModel>, hk::DrawModelVars {
    explicit DrawChamsModel(hk::DrawModelVars& input);
    ~DrawChamsModel() override;
    int type = 0;
    ui::VisualsChamsBuilder* settings = nullptr;
    hk::DrawModelVars* original;
};
}
