#pragma once
#include "gamesceneview.hpp"
#include "../csgo-x86/esp_element_base.hpp"
#include "../aw-core-x86/matrix4.hpp"
#include "../aw-core-x86/vector3.hpp"

#include "../csgo-x86/esp_projection.hpp"

namespace aw::csgo::mod { class GameSceneEntity; }
namespace aw::csgo::ui {
class EspSceneView : public GameSceneView, public mod::EspProjection {
public:
    EspSceneView(aw::ui::ObjectBase* parent, mod::GameScene* scene);
    ~EspSceneView() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    bool WorldToScreen(const Vector3& point, Vector2* screen) override;
private:
    friend class VisualsEspBuilder;
    aw::ui::Coord dragStart;
    mod::EspElementBase* dragged = nullptr;
    cheat::EspPosition hoveredAnchor = cheat::EspPosition::Center;
    float dragTime = 0;
    mod::GameSceneEntity* model = nullptr;
    aw::ui::Rect viewport;
    Vector3 cameraOrigin;
    Matrix4 worldToClip;
};
}
