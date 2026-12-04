#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class EspSound : public Module<EspSound> {};
namespace impl {
struct EspSoundItem {
    int id;
    float alpha, radius;
    int entityIndex;
    Vector3 position;
};
class EspSound : public mod::EspSound {
public:
    EspSound();
private:
    void OnRender(gfx::RenderFrame&);
    int field8 = 0;
    std::vector<EspSoundItem> items;
};
}
}
namespace aw {
template<> csgo::mod::EspSound* ModuleWithFactory<csgo::mod::EspSound>::CreateModule();
}
