#pragma once
#include "gamescene.hpp"
#include "../aw-core-x86/modulesystem.hpp"
namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::hk { class ViewRender; }
namespace aw::csgo::mod {
struct GameSceneRenderTarget {
    int width, height;
    sdk::Texture* texture;
};
class GameSceneRenderer : public Module<GameSceneRenderer> {
public:
    GameSceneRenderer();
    ~GameSceneRenderer() override;
    std::unique_ptr<GameScene> CreateScene();
protected:
    void OnPreDrawModel(hk::DrawModel& event);
    void OnPostDrawModel(hk::DrawModel& event);
    void OnRender(gfx::RenderFrame& frame);
    hk::ViewRender* viewRender;
    std::vector<GameScene*> scenes;
    std::vector<GameSceneRenderTarget> targets;
};
extern GameSceneRenderer* g_gameSceneRenderer;
}

namespace aw {
template<> csgo::mod::GameSceneRenderer* ModuleMgr::CreateModule<csgo::mod::GameSceneRenderer>();
}
