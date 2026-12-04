#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::lua {
class LibGlobalVars : public aw::lua::Library<LibGlobalVars> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void TickInterval(aw::lua::State& state);
    void TickCount(aw::lua::State& state);
    void RealTime(aw::lua::State& state);
    void CurTime(aw::lua::State& state);
    void FrameCount(aw::lua::State& state);
    void FrameTime(aw::lua::State& state);
    void AbsoluteFrameTime(aw::lua::State& state);
    void MaxClients(aw::lua::State& state);
};
} // namespace aw::csgo::lua
