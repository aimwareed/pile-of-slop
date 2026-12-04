#include "state.hpp"
#include <lua.hpp>

namespace aw::lua {

State::State(lua_State* state) : state_(state), argCount_(lua_gettop(state)) {}
State::~State() = default;

void State::Call(int results) { lua_pcall(state_, retCount_, results, 0); }
void State::Error(const char* message) { retCount_ = luaL_error(state_, "%s", message); }
int State::GetArgCount() { return argCount_; }
int State::GetRetCount() { return retCount_; }
void State::PopResults() {
    if (retCount_ > 0) lua_pop(state_, retCount_);
    retCount_ = 0;
}

Reference State::GetGlobal(const char* name) {
    lua_getglobal(state_, name);
    Reference value(state_);
    // The original pops one more stack entry after the registry reference takes the global.
    if (lua_gettop(state_) > 0) lua_pop(state_, 1);
    return value;
}

const char* State::GetScriptName(int level) {
    lua_Debug frame{};
    while (lua_getstack(state_, level++, &frame) && lua_getinfo(state_, "S", &frame)) {
        if (frame.source[0] == '@') return frame.source + 1;
        if (frame.source[0] != '=') break;
    }
    return "";
}

const char* State::GetScriptName() { return GetScriptName(1); }
int State::GetType(int index) { return lua_type(state_, index + retCount_); }
double State::GetNumber(int index) { return lua_tonumber(state_, index + retCount_); }
template<> int State::Get<int>(int index) { return lua_tointeger(state_, index + retCount_); }
template<> unsigned char State::Get<unsigned char>(int index) { return static_cast<unsigned char>(Get<int>(index)); }
template<> float State::Get<float>(int index) { return static_cast<float>(GetNumber(index)); }
template<> bool State::Get<bool>(int index) {
    if (GetType(index) == LUA_TBOOLEAN) return lua_toboolean(state_, index + retCount_) != 0;
    return Get<int>(index) != 0;
}
template<> std::string_view State::Get<std::string_view>(int index) {
    std::size_t size = 0;
    const char* value = luaL_optlstring(state_, index + retCount_, "", &size);
    return value ? std::string_view(value, size) : std::string_view("");
}
template<> std::string State::Get<std::string>(int index) { return std::string(Get<std::string_view>(index)); }
int State::GetInteger(int index) { return Get<int>(index); }
bool State::GetBoolean(int index) { return Get<bool>(index); }
std::string_view State::GetString(int index) { return Get<std::string_view>(index); }
lua_State* State::L() { return state_; }

void* State::NewUserdata(std::size_t size) {
    void* storage = lua_newuserdata(state_, size);
    ++retCount_;
    return storage;
}
void State::PushValue(int index) { lua_pushvalue(state_, index); ++retCount_; }
template<> void State::Push<std::string_view>(const std::string_view& value) {
    lua_pushlstring(state_, value.data(), value.size());
    ++retCount_;
}
template<> void State::Push<std::vector<unsigned char>>(const std::vector<unsigned char>& value) {
    lua_pushlstring(state_, reinterpret_cast<const char*>(value.data()), value.size());
    ++retCount_;
}
template<> void State::Push<int>(const int& value) { lua_pushinteger(state_, value); ++retCount_; }
template<> void State::Push<unsigned int>(const unsigned int& value) { Push<int>(static_cast<int>(value)); }
template<> void State::Push<float>(const float& value) { PushNumber(value); }
void State::PushString(std::string_view text) { Push(text); }
void State::PushNumber(double value) { lua_pushnumber(state_, value); ++retCount_; }
void State::PushInteger(int value) { Push(value); }
void State::PushBoolean(bool value) { lua_pushboolean(state_, value); ++retCount_; }

void State::PushClosure(int (*fn)(lua_State*), int upvalues) {
    lua_pushcclosure(state_, fn, upvalues);
    retCount_ += 1 - upvalues;
}

void State::Replace(int index) {
    lua_replace(state_, index);
    --retCount_;
}

int State::UpvalueIndex(int index) { return lua_upvalueindex(index); }

template void State::Error<>(fmt::format_string<>);
template void State::Error<std::string&>(fmt::format_string<std::string&>, std::string&);
template void State::Error<std::string_view&>(fmt::format_string<std::string_view&>, std::string_view&);

}
