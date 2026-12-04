#pragma once
#include "delaunay.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <map>

namespace aw { class Vector3; }
namespace aw::gfx { class RenderContext; }
namespace aw::csgo::hk { struct OnAddEntityCallback; struct OnRemoveEntityCallback; }
namespace aw::csgo::sdk { class Inferno; }
namespace aw::csgo::mod {
struct EspDraw;
class EspInferno : public Module<EspInferno> {
protected:
    virtual void DrawWarning(gfx::RenderContext*, sdk::Inferno*, const Vector3&) = 0;
};
namespace impl {
class EspInferno : public mod::EspInferno {
public:
    EspInferno();
    ~EspInferno() override;
private:
    void DrawWarning(gfx::RenderContext*, sdk::Inferno*, const Vector3&) override;
    void DrawTriangles(gfx::RenderContext*, sdk::Inferno*, gfx::Color);
    void OnInit(CommonInit&), OnEspDraw(EspDraw&);
    void OnAddEntity(hk::OnAddEntityCallback&), OnRemoveEntity(hk::OnRemoveEntityCallback&);
    int field8 = 0;
    gfx::ResourceRef<gfx::Texture> arrow;
    std::map<int, float> spawnTimes;
    std::vector<dt::Vector2> points;
    std::vector<int> fireIndices;
    std::vector<float> heights;
    dt::Delaunay mesh;
};
}
}
namespace aw {
template<> csgo::mod::EspInferno* ModuleWithFactory<csgo::mod::EspInferno>::CreateModule();
}
