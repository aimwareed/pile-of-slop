#pragma once
#include "../csgo-sdk-x86/studiorender.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace aw::csgo::hk { struct DrawModel; }
namespace aw::csgo::mod {
class GameScene;
struct GameSceneModel {
    GameSceneModel() = default;
    GameSceneModel(const GameSceneModel&);
    std::string path;
    sdk::StudioHdr* header = nullptr;
    int handle = -1;
};
class GameSceneEntity {
public:
    GameSceneEntity();
    virtual ~GameSceneEntity();
    virtual bool Prepare();
    virtual void PrecacheModel();
    virtual void PreDrawModel(hk::DrawModel&);
    virtual void PostDrawModel(hk::DrawModel&);
    void AddMergedModel(std::string_view path);
    void ClearMergedModels();
    bool IsMergedStudioHdr(sdk::StudioHdr* header);
    void Render();
    void SetAngles(const EulerAngles& value);
    void SetBaseModel(std::string_view path);
    void SetOrigin(const Vector3& value);

    bool enabled = true, drawing = false, followCamera = false, reload = true;
    GameScene* scene = nullptr;
    sdk::EconItemMergedMDL::Owned model{nullptr, nullptr};
    sdk::CustomMaterialOwner* materials = nullptr;
    GameSceneModel base;
    std::vector<GameSceneModel> merged;
    Vector3 origin;
    EulerAngles angles;
    Matrix3x4* bones = nullptr;
};
}
