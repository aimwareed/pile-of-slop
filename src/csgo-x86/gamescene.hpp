#pragma once
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/d3d9_texture.hpp"
#include "../csgo-sdk-x86/camera.hpp"

namespace aw::csgo::hk { struct DrawModel; }
namespace aw::csgo::sdk {
// Only the render-target fields read by GameSceneView have been recovered.
class Texture {
public:
    struct Handle { char fields0[12]; IDirect3DTexture9* native; };
    char fields0[80];
    Handle** handles;
};
}
namespace aw::csgo::mod {
class GameSceneEntity;
class GameScene {
public:
    GameScene();
    virtual void OnPreDrawModel(hk::DrawModel& event);
    virtual void OnPostDrawModel(hk::DrawModel& event);
    void AttachEntity(GameSceneEntity* entity);
    void CalcCamera(Vector3& origin, EulerAngles& angles, Matrix4& view, Matrix4& projection, Matrix4& combined);
    void Render(sdk::Texture* target);
protected:
    bool BeginScene(sdk::Texture* target);
public:
    EulerAngles angles;
    float distance = 64, baseDistance = 64;
    gfx::Color clearColor{0, 0, 0, 0};
    bool requested = false, rendering = false, rotateLight = true;
    float fov = 90;
    sdk::Texture* target = nullptr;
    gfx::ResourceRef<gfx::D3D9RawTexture> preview;
    int width = 512, height = 512;
    std::vector<GameSceneEntity*> entities;
    GameSceneEntity* drawing = nullptr;
};
}
