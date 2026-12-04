#include "lib_global.hpp"
#include "context.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include <lua.hpp>

namespace aw::lua {
void LibGlobal::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("_G");
    AddCFunction("print", BindThunk<&LibGlobal::print>);
    AddCFunction("dofile", BindThunk<&LibGlobal::dofile>);
    AddCFunction("loadfile", BindThunk<&LibGlobal::loadfile>);
    AddCFunction("RunScript", BindThunk<&LibGlobal::RunScript>);
    AddCFunction("LoadScript", BindThunk<&LibGlobal::LoadScript>);
    AddCFunction("UnloadScript", BindThunk<&LibGlobal::UnloadScript>);
    AddCFunction("GetScriptName", BindThunk<&LibGlobal::GetScriptName>);
    EndTable();
}

void LibGlobal::print(State& state) {
    lua_State* lua = state.L();
    lua_getglobal(lua, "tostring");
    for (int i = 1; i <= state.GetArgCount(); ++i) {
        lua_pushvalue(lua, -1);
        lua_pushvalue(lua, i);
        lua_pcall(lua, 1, 1, 0);
        const char* text = lua_tostring(lua, -1);
        if (!text) { state.Error("'tostring' must return a string to 'print'"); return; }
        if (i > 1) context->Print("\t");
        context->Print(text);
        lua_pop(lua, 1);
    }
    context->Print("\n");
}
void LibGlobal::dofile(State& state) { state.Error("Use LoadScript instead."); }
void LibGlobal::loadfile(State& state) { state.Error("Use LoadScript instead."); }
void LibGlobal::RunScript(State& state) { LoadScript(state); }
void LibGlobal::LoadScript(State& state) {
    if (state.GetArgCount() < 1) return;
    // RunFile can clear the caller's Lua stack while executing the next script.
    const std::string filename(state.GetString(1));
    context->RunFile(filename);
    if (lua_gettop(state.L()) >= 2) state.PushValue(2);
}
void LibGlobal::UnloadScript(State& state) {
    if (state.GetArgCount() < 1) return;
    const std::string filename(state.GetString(1));
    if (filename.empty()) return;
    aw::lua::UnloadScript event;
    event.name = filename;
    GetModuleSystem()->RunCallbacks(event);
}
void LibGlobal::GetScriptName(State& state) { state.PushString(state.GetScriptName()); }
} // namespace aw::lua
