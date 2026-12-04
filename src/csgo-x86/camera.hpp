#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-hk-x86/view_events.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class Camera : public Module<Camera> {};
namespace impl {
class Camera : public mod::Camera {
public:
    Camera();
private:
    void OnFrame(gfx::RenderFrame&);
    void OnAllowThirdPersonCamera(hk::AllowThirdPersonCamera&);
    void OnOverrideView(hk::OverrideView&);
    void OnPreCalcView(hk::PlayerCalcView&), OnPostCalcView(hk::PlayerCalcView&);
    std::byte fields8[5]{};
    bool lastThirdPerson = false;
    Vector3 savedOrigin;
};
}
}
namespace aw {
template<> csgo::mod::Camera* ModuleWithFactory<csgo::mod::Camera>::CreateModule();
}
