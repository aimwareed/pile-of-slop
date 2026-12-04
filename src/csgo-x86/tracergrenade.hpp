#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::csgo::mod {
struct EspDraw;
class EspGrenadeOverlay : public Module<EspGrenadeOverlay> {};
namespace impl {
class EspGrenadeOverlay : public mod::EspGrenadeOverlay {
public:
    EspGrenadeOverlay();
private:
    void OnEspDraw(EspDraw&);
    int field8 = 0;
};
}
}
namespace aw {
template<> csgo::mod::EspGrenadeOverlay* ModuleWithFactory<csgo::mod::EspGrenadeOverlay>::CreateModule();
}
