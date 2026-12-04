#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::mod {
class EspBulletTracer : public Module<EspBulletTracer> {};
namespace impl {
class EspBulletTracer : public mod::EspBulletTracer {
public:
    EspBulletTracer();
private:
    struct TracerPath { Vector3 start, end; };
    struct TracerEntry {
        TracerEntry() = default;
        TracerEntry(const TracerEntry&);
        TracerEntry(TracerEntry&&) noexcept = default;
        TracerEntry& operator=(TracerEntry&&) noexcept = default;
        ~TracerEntry();
        sdk::CSPlayer* player;
        float expires;
        std::vector<TracerPath> paths;
        gfx::Color color;
    };
    void OnInit(CommonInit&);
    void OnFireGameEvent(hk::GameEvent&);
    void OnRender(gfx::RenderFrame&);
    void DrawBeam(gfx::RenderFrame&, const Vector3&, const Vector3&, const gfx::Color&, float);
    void DrawBeamHitSide(gfx::RenderFrame&, const Vector3&, const Vector3&, const gfx::Color&, float);
    int field8 = 0;
    gfx::ResourceRef<gfx::Texture> beam, impact;
    bool collectImpacts = false;
    std::vector<TracerEntry> entries;
};
}
}
namespace aw {
template<> csgo::mod::EspBulletTracer* ModuleWithFactory<csgo::mod::EspBulletTracer>::CreateModule();
}
