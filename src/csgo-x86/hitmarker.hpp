#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/vector3.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <array>

namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class Hitmarker : public Module<Hitmarker> {};
namespace impl {
class Hitmarker : public mod::Hitmarker {
public:
    Hitmarker();
private:
    void OnInit(CommonInit&);
    void OnGameEvent(hk::GameEvent&);
    void OnRender(gfx::RenderFrame&);
    void Add(sdk::CSPlayer* player);

    unsigned int field8{};
    gfx::ResourceRef<gfx::Texture> texture;
    struct Marker { float remaining; Vector3 position; };
    std::array<Marker, 64> markers{};
    unsigned int count = 0;
};
#if defined(_M_IX86) || defined(__i386__)
static_assert(sizeof(Hitmarker) == 0x414);
#endif
}
}
namespace aw {
template<> csgo::mod::Hitmarker* ModuleWithFactory<csgo::mod::Hitmarker>::CreateModule();
}
