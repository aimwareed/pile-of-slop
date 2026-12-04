#include "lib_vector.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/eulerangles.hpp"
#include <lua.hpp>

namespace aw::lua {
Vector3 LuaPopVector(State& state, int index) {
    auto* lua = state.L();
    const bool table = lua_istable(lua, index);
    if (table) {
        lua_rawgeti(lua, index, 1);
        lua_rawgeti(lua, index, 2);
        lua_rawgeti(lua, index, 3);
        index = -3;
    }
    Vector3 value{static_cast<float>(lua_tonumber(lua, index)),
                  static_cast<float>(lua_tonumber(lua, index + 1)),
                  static_cast<float>(lua_tonumber(lua, index + 2))};
    if (table) lua_pop(lua, 3);
    return value;
}
void LuaPushVector(State& state, const Vector3& value) {
    state.PushNumber(value.x);
    state.PushNumber(value.y);
    state.PushNumber(value.z);
}
void LuaVectorOperation(State& state, Vector3 (*op)(const Vector3&, const Vector3&)) {
    const int count = state.GetArgCount();
    if (count != 2 && count != 4 && count != 6) return;
    const auto a = LuaPopVector(state, 1);
    Vector3 b;
    if (count == 4 || (count == 2 && state.GetType(2) == LUA_TNUMBER)) {
        const float scale = static_cast<float>(lua_tonumber(state.L(), state.GetRetCount() + count));
        b = {scale, scale, scale};
    } else b = LuaPopVector(state, count == 2 ? 2 : 4);
    LuaPushVector(state, op(a, b));
}
void LibVector::Add(State& state) {
    LuaVectorOperation(state, [](const Vector3& a, const Vector3& b) { return Vector3{a.x + b.x, a.y + b.y, a.z + b.z}; });
}
void LibVector::Subtract(State& state) {
    LuaVectorOperation(state, [](const Vector3& a, const Vector3& b) { return Vector3{a.x - b.x, a.y - b.y, a.z - b.z}; });
}
void LibVector::Multiply(State& state) {
    LuaVectorOperation(state, [](const Vector3& a, const Vector3& b) { return Vector3{a.x * b.x, a.y * b.y, a.z * b.z}; });
}
void LibVector::Divide(State& state) {
    LuaVectorOperation(state, [](const Vector3& a, const Vector3& b) { return Vector3{a.x / b.x, a.y / b.y, a.z / b.z}; });
}
namespace {
bool hasVector(State& state) { return state.GetArgCount() == 1 || state.GetArgCount() == 3; }
EulerAngles readAngles(State& state) {
    auto v = LuaPopVector(state, 1);
    return {v.x, v.y, v.z};
}
}
void LibVector::Length(State& state) {
    if (hasVector(state)) state.PushNumber(LuaPopVector(state, 1).Length());
}
void LibVector::LengthSqr(State& state) {
    if (hasVector(state)) state.PushNumber(LuaPopVector(state, 1).LengthSqr());
}
void LibVector::Distance(State& state) {
    const int count = state.GetArgCount();
    if (count != 2 && count != 6) return;
    const auto a = LuaPopVector(state, 1);
    const auto b = LuaPopVector(state, count == 2 ? 2 : 4);
    state.PushNumber(Vector3{b.x - a.x, b.y - a.y, b.z - a.z}.Length());
}
void LibVector::Normalize(State& state) {
    if (hasVector(state)) LuaPushVector(state, LuaPopVector(state, 1).Normalized());
}
void LibVector::Angles(State& state) {
    if (!hasVector(state)) return;
    const auto angles = LuaPopVector(state, 1).Angles();
    LuaPushVector(state, {angles.pitch, angles.yaw, angles.roll});
}
void LibVector::AngleForward(State& state) {
    if (hasVector(state)) LuaPushVector(state, readAngles(state).Forward());
}
void LibVector::AngleRight(State& state) {
    if (hasVector(state)) LuaPushVector(state, readAngles(state).Right());
}
void LibVector::AngleUp(State& state) {
    if (hasVector(state)) LuaPushVector(state, readAngles(state).Up());
}
void LibVector::AngleNormalize(State& state) {
    if (!hasVector(state)) return;
    if (state.GetArgCount() == 1 && state.GetType(1) != LUA_TTABLE) {
        float angle = static_cast<float>(std::fmod(lua_tonumber(state.L(), state.GetRetCount() + 1), 360.0));
        if (angle > 180.0f) angle -= 360.0f;
        if (angle < -180.0f) angle += 360.0f;
        state.PushNumber(angle);
    } else {
        auto angles = readAngles(state);
        angles.Normalize();
        LuaPushVector(state, {angles.pitch, angles.yaw, angles.roll});
    }
}
void LibVector::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("vector");
    AddCFunction("Add", BindThunk<&LibVector::Add>);
    AddCFunction("Subtract", BindThunk<&LibVector::Subtract>);
    AddCFunction("Multiply", BindThunk<&LibVector::Multiply>);
    AddCFunction("Divide", BindThunk<&LibVector::Divide>);
    AddCFunction("Length", BindThunk<&LibVector::Length>);
    AddCFunction("LengthSqr", BindThunk<&LibVector::LengthSqr>);
    AddCFunction("Distance", BindThunk<&LibVector::Distance>);
    AddCFunction("Normalize", BindThunk<&LibVector::Normalize>);
    AddCFunction("Angles", BindThunk<&LibVector::Angles>);
    AddCFunction("AngleForward", BindThunk<&LibVector::AngleForward>);
    AddCFunction("AngleRight", BindThunk<&LibVector::AngleRight>);
    AddCFunction("AngleUp", BindThunk<&LibVector::AngleUp>);
    AddCFunction("AngleNormalize", BindThunk<&LibVector::AngleNormalize>);
    EndTable();
}
} // namespace aw::lua
