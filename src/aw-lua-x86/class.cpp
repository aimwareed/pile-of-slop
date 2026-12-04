#include "class.hpp"
#include "context.hpp"
#include "lj_cutils.hpp"
#include "lj_utils.hpp"
#include <lua.hpp>

namespace aw::lua {
ClassBase::ClassBase() = default;
ClassBase::~ClassBase() = default;

void* ClassBase::GetUserdata(lua_State* state, int index) const {
    void* value = lj_get_userdata(state, index, metatable);
    if (!value) luaL_error(state, "Invalid object: %s", name.c_str());
    return value;
}
void ClassBase::AttachMetatable(lua_State* state) {
    luaL_getmetatable(state, name.c_str());
    lua_setmetatable(state, -2);
    if (!metatable) metatable = lj_get_metatable(state, -1);
}
void ClassBase::Init(Context* owner) {
    context = owner;
    lua = owner->state;
}
void ClassBase::Commit() {
    luaL_newmetatable(lua, name.c_str());
    for (const auto& [key, fn] : metamethods) {
        lua_pushcfunction(lua, fn);
        lua_setfield(lua, -2, key.c_str());
    }
    lua_pop(lua, 1);
    if (create) {
        lua_pushcfunction(lua, create);
        lua_setglobal(lua, name.c_str());
    }
    metatable = nullptr;
}

namespace {
LuaJITString propertyKey(State& state) {
    return LuaJITString(state.Get<std::string_view>(2));
}
}
void ClassBase::__index(void* object, State& state) {
    if (state.GetArgCount() < 2) return;
    const auto key = propertyKey(state);
    const auto method = methods.find(key);
    if (method != methods.end()) state.PushClosure(method->second, 0);
    else if (auto prop = properties.find(key); prop != properties.end()) prop->second.get(object, state);
}
void ClassBase::__newindex(void* object, State& state) {
    if (state.GetArgCount() < 3) return;
    if (auto prop = properties.find(propertyKey(state)); prop != properties.end()) prop->second.set(object, state);
}
void ClassBase::__metatable(void*, State& state) { state.Error("Metatable locked."); }
} // namespace aw::lua
