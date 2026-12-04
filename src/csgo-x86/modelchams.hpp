#pragma once
#include "chamsmaterial.hpp"
#include "draw_chams_model.hpp"

namespace aw::csgo::hk { struct DrawWorldLists; struct LevelInit; struct DoPostScreenSpaceEffects; struct ListLeavesInBox; }
namespace aw::csgo::ui { enum class ChamsMaterialType : int; }
namespace aw::csgo::mod {
enum class ModelChamsType : int { Normal, Backtrack, Ghost, OnShot, Preview };
extern hk::StudioRender* g_studioRenderHook;
namespace impl {
class ModelChams : public mod::ModelChams {
public:
    ModelChams();
    bool ShouldChams(sdk::BaseEntity*) override;
    bool IsRenderingAllowed(hk::DrawModelVars*) override;
protected:
    ui::VisualsChamsBuilder* GetBuilder(sdk::BaseEntity*, ModelChamsType);
    void LoadMaterials();
    void OnDrawModel(hk::DrawModel&);
    void OnDrawChamsModel(DrawChamsModel&);
    void OnDrawWorldLists(hk::DrawWorldLists&);
    void OnLevelInit(hk::LevelInit&);
    void OnDoPostScreenSpaceEffects(hk::DoPostScreenSpaceEffects&);
    void OnDoPostScreenSpaceEffectsFinish(hk::DoPostScreenSpaceEffects&);
    void OnListLeavesInBox(hk::ListLeavesInBox&);
private:
    bool CanDrawEngineEffects();
    ChamsMaterial* SelectMaterial(ui::ChamsMaterialType, bool occluded);
    std::byte fields8[7]{};
    bool materialsLoaded = false;
    struct MaterialPair { ChamsMaterial visible, occluded; };
    MaterialPair flat, color, metallic;
    ChamsMaterial wireframe;
    MaterialPair glow, pearlescent, bubble;
    bool drawingGlow = false;
    int lastWorldFrame = -1;
};
}
}
namespace aw {
template<> csgo::mod::ModelChams* ModuleWithFactory<csgo::mod::ModelChams>::CreateModule();
}
