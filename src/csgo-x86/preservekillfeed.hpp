#pragma once
#include "../aw-core-x86/modulesystem.hpp"

namespace aw::gfx { struct RenderFrame; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::mod {
class PreserveKillfeed : public Module<PreserveKillfeed> {};
namespace impl {
class PreserveKillfeed : public mod::PreserveKillfeed {
public:
    PreserveKillfeed();
private:
    void* GetHudDeathNotice();
    void OnGameEvent(hk::GameEvent&);
    void OnRender(gfx::RenderFrame&);
    char fields8[2]{};
    bool enabled = false;
};
}
}
namespace aw {
template<> csgo::mod::PreserveKillfeed* ModuleWithFactory<csgo::mod::PreserveKillfeed>::CreateModule();
}
