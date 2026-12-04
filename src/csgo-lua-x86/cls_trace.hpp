#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"

namespace aw::csgo::lua {
class ClsPlane : public aw::lua::Class<ClsPlane, sdk::cplane_t, true> {
public:
    void Init(aw::lua::Context* owner) override;
};
class ClsSurface : public aw::lua::Class<ClsSurface, sdk::csurface_t, true> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    static void GetName(sdk::csurface_t* surface, aw::lua::State& state);
    static void SetName(sdk::csurface_t* surface, aw::lua::State& state);
};
class ClsTrace : public aw::lua::Class<ClsTrace, sdk::Trace, false> {
public:
    void Init(aw::lua::Context* owner) override;
private:
    static void GetEntity(sdk::Trace* trace, aw::lua::State& state);
    static void SetEntity(sdk::Trace* trace, aw::lua::State& state);
    void __gc(sdk::Trace* trace, aw::lua::State& state);
};
} // namespace aw::csgo::lua
