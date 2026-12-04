#include "gamescene.hpp"
#include "gamescene_entity.hpp"
#include "../aw-gfx-x86/renderresources.hpp"

namespace aw::csgo::mod {
extern gfx::RenderResources* g_renderResources;

GameScene::GameScene() {
    auto raw = g_renderResources->CreateRawTexture(0, 0, 1);
    preview.Reset(static_cast<gfx::D3D9RawTexture*>(raw.Get()));
}
void GameScene::AttachEntity(GameSceneEntity* entity) {
    entity->scene = this;
    entities.emplace_back(entity);
}
void GameScene::CalcCamera(Vector3& origin, EulerAngles& cameraAngles, Matrix4& view,
                           Matrix4& projection, Matrix4& combined) {
    const auto forward = angles.Forward();
    origin = {-distance * forward.x, -distance * forward.y, -distance * forward.z};
    cameraAngles = angles;
    const sdk::Camera camera{origin, angles, fov, 1, 1, 1000, -1, -1};
    sdk::ComputeViewMatrix(&view, camera);
    sdk::ComputeProjectionMatrix(&projection, camera, width, height);
    combined = projection.Multiply(view);
}
bool GameScene::BeginScene(sdk::Texture* destination) {
    Vector3 cameraOrigin;
    EulerAngles cameraAngles;
    Matrix4 view, projection, combined;
    CalcCamera(cameraOrigin, cameraAngles, view, projection, combined);
    auto* materials = sdk::MaterialSystem::Get();
    auto* studio = sdk::StudioRender::Get();
    auto* ctx = materials->vtable->getRenderContext(materials);
    const auto& draw = *ctx->vtable;
    draw.beginRender(ctx);
    target = destination;
    draw.pushRenderTarget(ctx, destination, 0, 0, 512, 512);
    draw.matrixMode(ctx, 10);
    draw.pushMatrix(ctx);
    draw.loadIdentity(ctx);
    draw.matrixMode(ctx, 0);
    draw.pushMatrix(ctx);
    draw.loadMatrix(ctx, view);
    draw.matrixMode(ctx, 1);
    draw.pushMatrix(ctx);
    draw.loadMatrix(ctx, projection);
    draw.clearColor(ctx, clearColor.r, clearColor.g, clearColor.b, clearColor.a);
    draw.clearBuffers(ctx, true, true, false);
    static auto* defaultCubemap = materials->vtable->findTexture(materials, "editor/cubemap.hdr", nullptr, true, 0);
    draw.bindLocalCubemap(ctx, defaultCubemap);
    draw.fogMode(ctx, 0);
    draw.setIntParameter(ctx, 10, 0);
    const float white[]{1, 1, 1};
    studio->vtable->setAlphaModulation(studio, 1);
    studio->vtable->setColorModulation(studio, white);

    sdk::MaterialLightingState lighting{};
    for (auto& face : lighting.ambient) face = {0.15f, 0.15f, 0.15f};
    auto& light = lighting.lights[lighting.lightCount++];
    light.type = sdk::LightDesc::Directional;
    light.color = {1.5f, 1.8f, 2};
    light.direction = Vector3{0.8f, 0.3f, -0.6f}.Normalized();
    if (rotateLight) light.direction = light.direction.Transform(Matrix3x4(angles, {}));
    light.attenuation0 = 1;
    light.RecalculateDerivedValues();
    draw.setLightingState(ctx, lighting);
    for (auto* entity : entities) {
        if (entity->enabled && entity->followCamera) {
            entity->SetOrigin(cameraOrigin);
            entity->SetAngles(cameraAngles);
        }
    }
    return true;
}
void GameScene::OnPreDrawModel(hk::DrawModel& event) {
    if (drawing) drawing->PreDrawModel(event);
}
void GameScene::OnPostDrawModel(hk::DrawModel& event) {
    if (drawing) drawing->PostDrawModel(event);
}
void GameScene::Render(sdk::Texture* destination) {
    if (!requested) return;
    bool ready = true;
    for (auto* entity : entities) {
        if (entity->enabled && !entity->Prepare()) ready = false;
    }
    if (ready && BeginScene(destination)) {
        rendering = true;
        for (auto* entity : entities) {
            if (!entity->enabled) continue;
            drawing = entity;
            entity->Render();
            drawing = nullptr;
        }
        rendering = false;
        auto* materials = sdk::MaterialSystem::Get();
        auto* ctx = materials->vtable->getRenderContext(materials);
        const auto& draw = *ctx->vtable;
        draw.popRenderTarget(ctx);
        for (int mode : {10, 0, 1}) {
            draw.matrixMode(ctx, mode);
            draw.popMatrix(ctx);
        }
        draw.flush(ctx, false);
        draw.endRender(ctx);
    }
    requested = false;
}
}
