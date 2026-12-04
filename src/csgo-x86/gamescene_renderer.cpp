#include "gamescene_renderer.hpp"
#include "../csgo-hk-x86/view_events.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"
#include <algorithm>
#include <new>

namespace aw {
template<> csgo::mod::GameSceneRenderer* ModuleMgr::CreateModule<csgo::mod::GameSceneRenderer>() {
    return new (std::nothrow) csgo::mod::GameSceneRenderer();
}
}

namespace aw::csgo::mod {
GameSceneRenderer* g_gameSceneRenderer;

GameSceneRenderer::GameSceneRenderer() : viewRender(GetModuleSystem()->FindOrCreateModule<hk::ViewRender>()) {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &GameSceneRenderer::OnRender);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &GameSceneRenderer::OnPreDrawModel);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &GameSceneRenderer::OnPostDrawModel);
}

GameSceneRenderer::~GameSceneRenderer() = default;
std::unique_ptr<GameScene> GameSceneRenderer::CreateScene() {
    auto scene = std::make_unique<GameScene>();
    scenes.push_back(scene.get());
    return scene;
}
void GameSceneRenderer::OnPreDrawModel(hk::DrawModel& event) {
    for (auto* scene : scenes) {
        if (scene->rendering) {
            scene->OnPreDrawModel(event);
            return;
        }
    }
}
void GameSceneRenderer::OnPostDrawModel(hk::DrawModel& event) {
    for (auto* scene : scenes) {
        if (scene->rendering) {
            scene->OnPostDrawModel(event);
            return;
        }
    }
}
void GameSceneRenderer::OnRender(gfx::RenderFrame&) {
    auto count = std::count_if(scenes.begin(), scenes.end(), [](GameScene* scene) { return scene->requested; });
    while (targets.size() < static_cast<std::size_t>(count)) {
        auto* materials = sdk::MaterialSystem::Get();
        ++materials->renderTargetAllocationDepth;
        auto* texture = materials->vtable->createRenderTarget(materials, 512, 512, 5, 11, 1);
        --materials->renderTargetAllocationDepth;
        targets.push_back({512, 512, texture});
    }
    std::size_t index = 0;
    for (auto* scene : scenes)
        if (scene->requested) scene->Render(targets[index++].texture);
}
}
