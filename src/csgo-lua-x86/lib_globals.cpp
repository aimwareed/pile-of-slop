#include "lib_globals.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"

namespace aw::csgo::lua {
using aw::lua::State;
using sdk::GlobalVars;

void LibGlobalVars::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("globals");
    AddCFunction("TickInterval", BindThunk<&LibGlobalVars::TickInterval>);
    AddCFunction("TickCount", BindThunk<&LibGlobalVars::TickCount>);
    AddCFunction("RealTime", BindThunk<&LibGlobalVars::RealTime>);
    AddCFunction("CurTime", BindThunk<&LibGlobalVars::CurTime>);
    AddCFunction("FrameCount", BindThunk<&LibGlobalVars::FrameCount>);
    AddCFunction("FrameTime", BindThunk<&LibGlobalVars::FrameTime>);
    AddCFunction("AbsoluteFrameTime", BindThunk<&LibGlobalVars::AbsoluteFrameTime>);
    AddCFunction("MaxClients", BindThunk<&LibGlobalVars::MaxClients>);
    EndTable();
}

void LibGlobalVars::TickInterval(State& state) { state.Push(GlobalVars::Client().interval_per_tick); }
void LibGlobalVars::TickCount(State& state) { state.Push(GlobalVars::Client().tickcount); }
void LibGlobalVars::RealTime(State& state) { state.Push(GlobalVars::Client().realtime); }
void LibGlobalVars::CurTime(State& state) { state.Push(GlobalVars::Client().curtime); }
void LibGlobalVars::FrameCount(State& state) { state.Push(GlobalVars::Client().framecount); }
void LibGlobalVars::FrameTime(State& state) { state.Push(GlobalVars::Client().frametime); }
void LibGlobalVars::AbsoluteFrameTime(State& state) { state.Push(GlobalVars::Client().absoluteframetime); }
void LibGlobalVars::MaxClients(State& state) { state.Push(GlobalVars::Client().maxClients); }
} // namespace aw::csgo::lua
