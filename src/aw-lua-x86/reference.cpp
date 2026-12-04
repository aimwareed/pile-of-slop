#include "reference.hpp"
#include "state.hpp"
#include <lua.hpp>

#include <algorithm>
#include <cctype>
#include <utility>

namespace aw::lua {

Reference::Reference() = default;

Reference::Reference(lua_State* state) : state_(state), owner_(State(state).GetScriptName()) {
    ref_ = luaL_ref(state_, LUA_REGISTRYINDEX);
}

Reference::Reference(lua_State* state, int index) : state_(state), owner_(State(state).GetScriptName()) {
    lua_pushvalue(state_, index);
    ref_ = luaL_ref(state_, LUA_REGISTRYINDEX);
}

Reference::Reference(const Reference& other) : state_(other.state_), owner_(other.owner_) {
    if (state_) {
        other.Push();
        ref_ = luaL_ref(state_, LUA_REGISTRYINDEX);
    }
}

Reference::Reference(Reference&& other) noexcept
    : state_(std::exchange(other.state_, nullptr)), ref_(std::exchange(other.ref_, LUA_REFNIL)),
      owner_(std::move(other.owner_)) {
    other.owner_.clear();
}

Reference& Reference::operator=(Reference&& other) noexcept {
    if (this != &other) {
        if (state_) luaL_unref(state_, LUA_REGISTRYINDEX, ref_);
        state_ = std::exchange(other.state_, nullptr);
        ref_ = std::exchange(other.ref_, LUA_REFNIL);
        owner_ = std::move(other.owner_);
        other.owner_.clear();
    }
    return *this;
}

Reference::~Reference() {
    if (state_) luaL_unref(state_, LUA_REGISTRYINDEX, ref_);
}

void Reference::Push() const {
    lua_rawgeti(state_, LUA_REGISTRYINDEX, ref_);
}

bool Reference::IsOwned(std::string_view script) {
    return script.empty() || std::equal(owner_.begin(), owner_.end(), script.begin(), script.end(),
        [](unsigned char a, unsigned char b) { return std::tolower(a) == std::tolower(b); });
}

}
