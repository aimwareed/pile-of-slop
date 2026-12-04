#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/color.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::mod {
class GameMaterials : public Module<GameMaterials> {};
namespace impl {
class GameMaterials : public mod::GameMaterials {
public:
    GameMaterials();
private:
    void OnPreRender(gfx::RenderFrame&);
    int field8 = 0;
    gfx::ColorF world{1,1,1,1}, props{1,1,1,1};
};
}
}
namespace aw {
template<> csgo::mod::GameMaterials* ModuleWithFactory<csgo::mod::GameMaterials>::CreateModule();
}
