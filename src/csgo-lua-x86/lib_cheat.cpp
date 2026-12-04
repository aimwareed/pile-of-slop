#include "lib_cheat.hpp"
#include "../aw-core-x86/loaderdata.hpp"
#include "../csgo-x86/localmove.hpp"

namespace aw::csgo::lua {
using aw::lua::State;
void LibCheat::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("cheat");
    AddCFunction("GetUserName", BindThunk<&LibCheat::GetUserName>);
    AddCFunction("GetUserID", BindThunk<&LibCheat::GetUserID>);
    AddCFunction("RequestSpeedBurst", BindThunk<&LibCheat::RequestSpeedBurst>);
    AddCFunction("IsFakeDucking", BindThunk<&LibCheat::IsFakeDucking>);
    EndTable();
}
void LibCheat::GetUserName(State& state) { state.PushString(GetLoaderData()->GetUsername()); }
void LibCheat::GetUserID(State& state) { state.Push(GetLoaderData()->GetUserId()); }
void LibCheat::RequestSpeedBurst(State&) { mod::g_localMovement->RequestSpeedBurst(); }
void LibCheat::IsFakeDucking(State& state) { state.PushBoolean(mod::g_antiaim->IsFakeDucking()); }
}
