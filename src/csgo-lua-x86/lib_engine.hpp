#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::lua {
class LibEngine : public aw::lua::Library<LibEngine> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void GetMapName(aw::lua::State& state);
    void GetPointContents(aw::lua::State& state);
    void GetServerIP(aw::lua::State& state);
    void GetViewAngles(aw::lua::State& state);
    void SetViewAngles(aw::lua::State& state);
    void TraceHull(aw::lua::State& state);
    void TraceLine(aw::lua::State& state);
};
}
