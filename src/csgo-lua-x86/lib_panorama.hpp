#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::sdk { class PanoramaUIEngine; }
namespace aw::csgo::lua {
class LibPanorama : public aw::lua::Library<LibPanorama> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void RunScript(aw::lua::State& state);
private:
    sdk::PanoramaUIEngine* panorama;
};
}
