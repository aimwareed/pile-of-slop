#include "cls_material.hpp"
#include <lua.hpp>
#include <vector>

namespace aw::csgo::lua {
using aw::lua::State;
using sdk::Material;

void ClsMaterial::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "Material";
    metamethods["__gc"] = Method<ClsMaterial, &ClsMaterial::__gc>;
    metamethods["__tostring"] = Method<ClsMaterial, &ClsMaterial::__tostring>;
    AddMethod<&ClsMaterial::GetName>("GetName");
    AddMethod<&ClsMaterial::GetTextureGroupName>("GetTextureGroupName");
    AddMethod<&ClsMaterial::AlphaModulate>("AlphaModulate");
    AddMethod<&ClsMaterial::ColorModulate>("ColorModulate");
    AddMethod<&ClsMaterial::SetMaterialVarFlag>("SetMaterialVarFlag");
    AddMethod<&ClsMaterial::SetShaderParam>("SetShaderParam");
}
void ClsMaterial::GetName(Material* material, State& state) {
    state.PushString(material->vtable->getName(material));
}
void ClsMaterial::GetTextureGroupName(Material* material, State& state) {
    state.PushString(material->vtable->getTextureGroupName(material));
}
void ClsMaterial::AlphaModulate(Material* material, State& state) {
    if (state.GetArgCount() >= 2) material->vtable->alphaModulate(material, state.GetNumber(2));
}
void ClsMaterial::ColorModulate(Material* material, State& state) {
    if (state.GetArgCount() >= 4)
        material->vtable->colorModulate(material, state.GetNumber(2), state.GetNumber(3), state.GetNumber(4));
}
void ClsMaterial::SetMaterialVarFlag(Material* material, State& state) {
    if (state.GetArgCount() >= 3)
        material->vtable->setMaterialVarFlag(material, state.GetInteger(2), state.GetBoolean(3));
}
void ClsMaterial::SetShaderParam(Material* material, State& state) {
    if (state.GetArgCount() < 3) return;
    bool found = false;
    auto* variable = material->vtable->findVar(material, state.GetString(2).data(), &found, false);
    if (!variable || !found) return;
    switch (state.GetType(3)) {
    case LUA_TBOOLEAN: variable->vtable->setInt(variable, state.GetBoolean(3)); break;
    case LUA_TNUMBER: variable->vtable->setFloat(variable, state.GetNumber(3)); break;
    case LUA_TSTRING: variable->vtable->setString(variable, state.GetString(3).data()); break;
    case LUA_TTABLE: {
        std::vector<float> values;
        auto* lua = state.L();
        lua_pushnil(lua);
        while (lua_next(lua, 3)) {
            values.push_back(static_cast<float>(lua_tonumber(lua, -1)));
            lua_pop(lua, 1);
        }
        variable->vtable->setVector(variable, values.data(), static_cast<int>(values.size()));
        break;
    }
    }
}
void ClsMaterial::__gc(Material* material, State&) { material->vtable->release(material); }
void ClsMaterial::__tostring(Material* material, State& state) { GetName(material, state); }
} // namespace aw::csgo::lua
