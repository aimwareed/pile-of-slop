#include "lib_engine.hpp"
#include "cls_trace.hpp"
#include "../aw-lua-x86/cls_eulerangles.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"

namespace aw::csgo::lua {
using aw::lua::ClsEulerAngles;
using aw::lua::ClsVector3;
using aw::lua::State;

void LibEngine::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("engine");
    AddCFunction("TraceLine", BindThunk<&LibEngine::TraceLine>);
    AddCFunction("TraceHull", BindThunk<&LibEngine::TraceHull>);
    AddCFunction("GetPointContents", BindThunk<&LibEngine::GetPointContents>);
    AddCFunction("GetMapName", BindThunk<&LibEngine::GetMapName>);
    AddCFunction("GetServerIP", BindThunk<&LibEngine::GetServerIP>);
    AddCFunction("GetViewAngles", BindThunk<&LibEngine::GetViewAngles>);
    AddCFunction("SetViewAngles", BindThunk<&LibEngine::SetViewAngles>);
    EndTable();
}
void LibEngine::GetMapName(State& state) {
    auto* engine = sdk::EngineClient::Get();
    state.PushString(engine->vtable->getLevelName(engine));
}
void LibEngine::GetServerIP(State& state) {
    if (auto* channel = sdk::GetNetChan()) state.PushString(channel->vtable->getAddress(channel));
}
void LibEngine::GetViewAngles(State& state) {
    auto* engine = sdk::EngineClient::Get();
    EulerAngles angles;
    engine->vtable->getViewAngles(engine, angles);
    state.Push(&angles);
}
void LibEngine::SetViewAngles(State& state) {
    if (state.GetArgCount() < 1) return;
    if (auto* angles = ClsEulerAngles::GetInstance()->Get(state.L(), state.GetRetCount() + 1)) {
        auto* engine = sdk::EngineClient::Get();
        engine->vtable->setViewAngles(engine, *angles);
    }
}
namespace {
Vector3 vectorArgument(State& state, int index) {
    return *state.GetPtr<Vector3>(index);
}
}
void LibEngine::GetPointContents(State& state) {
    if (state.GetArgCount() < 1) {
        state.Error("invalid parameters");
        return;
    }
    const Vector3 pos = vectorArgument(state, 1);
    const int mask = state.GetArgCount() >= 2 ? state.GetInteger(2) : -1;
    state.PushInteger(sdk::GetPointContents(pos, mask));
}
void LibEngine::TraceHull(State& state) {
    if (state.GetArgCount() < 4) {
        state.Error("invalid parameters");
        return;
    }
    const Vector3 from = vectorArgument(state, 1), to = vectorArgument(state, 2);
    const Vector3 mins = vectorArgument(state, 3), maxs = vectorArgument(state, 4);
    const int mask = state.GetArgCount() >= 5 ? state.GetInteger(5) : 0x6081;
    auto* trace = new sdk::Trace;
    sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(sdk::GetLocalPlayer()), 0);
    sdk::TraceHull(from, to, mins, maxs, mask, filter.GetBase(), trace);
    state.Push(trace);
}
void LibEngine::TraceLine(State& state) {
    if (state.GetArgCount() < 2) {
        state.Error("invalid parameters");
        return;
    }
    const Vector3 from = vectorArgument(state, 1), to = vectorArgument(state, 2);
    const int mask = state.GetArgCount() >= 3 ? state.GetInteger(3) : 0x6081;
    auto* trace = new sdk::Trace;
    sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(sdk::GetLocalPlayer()), 0);
    sdk::TraceLine(from, to, mask, filter.GetBase(), trace);
    state.Push(trace);
}
}
