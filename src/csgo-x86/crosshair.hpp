#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::gfx { class RenderSystem; struct RenderFrame; }
namespace aw::csgo::mod {
class Crosshair : public Module<Crosshair> {};
namespace impl {
class Crosshair : public mod::Crosshair {
public:
    Crosshair();
private:
    void OnInit(CommonInit&);
    void OnShutdown(CommonShutdown&);
    void OnRender(gfx::RenderFrame&);
    void DrawRecoilCrosshair(gfx::RenderFrame&);
    unsigned int field8 = 0;
    gfx::RenderSystem* renderer;
    gfx::ResourceRef<gfx::Texture> texture;
    bool active = false;
};
}
}
namespace aw {
template<> csgo::mod::Crosshair* ModuleWithFactory<csgo::mod::Crosshair>::CreateModule();
}
