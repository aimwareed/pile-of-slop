#pragma once
namespace aw::csgo::ui { class AntiAimSelection; class VisualsSkins; class VisualsChams; }
#include "../aw-ui-x86/object.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-core-x86/eulerangles.hpp"

namespace aw::csgo::mod { class GameScene; }
namespace aw::csgo::ui {
class GameSceneView : public aw::ui::Object<GameSceneView> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-999364383);
    GameSceneView(aw::ui::ObjectBase* parent, mod::GameScene* scene);
    ~GameSceneView() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    bool AllowVarHelper() override;
protected:
    friend class aw::csgo::ui::AntiAimSelection;
    friend class aw::csgo::ui::VisualsSkins;
    friend class aw::csgo::ui::VisualsChams;
    mod::GameScene* scene;
    gfx::ResourceRef<gfx::Texture> texture;
    float minZoom = 0.25f, maxZoom = 3, zoom = 1;
    bool cameraEnabled = true, mouseEnabled = true, rotating = false, zooming = false;
    aw::ui::Coord rotationCursor, zoomCursor;
    float pitchScale = 1;
    EulerAngles angles, minAngles{-90, -180, 0}, maxAngles{90, 180, 0};
    gfx::Color tint{255, 255, 255, 255};
};
}
