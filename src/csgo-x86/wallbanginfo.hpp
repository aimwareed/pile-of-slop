#pragma once
#include "tracewallbang.hpp"
#include "../aw-core-x86/modulesystem.hpp"
namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class EspWallbang : public Module<EspWallbang> {};
namespace impl {
class EspWallbang : public mod::EspWallbang {
public:
    EspWallbang();
private:
    void OnRender(gfx::RenderFrame&);
    int field8 = 0;
    TraceWallbang trace;
    float maxDistance = 0, baseDamage = 0;
};
}
}
namespace aw {
template<> csgo::mod::EspWallbang* ModuleWithFactory<csgo::mod::EspWallbang>::CreateModule();
}
