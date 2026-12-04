#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"

namespace aw::csgo::lua {
class ClsMaterial : public aw::lua::Class<ClsMaterial, sdk::Material, false> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void GetName(sdk::Material* material, aw::lua::State& state);
    void GetTextureGroupName(sdk::Material* material, aw::lua::State& state);
    void AlphaModulate(sdk::Material* material, aw::lua::State& state);
    void ColorModulate(sdk::Material* material, aw::lua::State& state);
    void SetMaterialVarFlag(sdk::Material* material, aw::lua::State& state);
    void SetShaderParam(sdk::Material* material, aw::lua::State& state);
    void __gc(sdk::Material* material, aw::lua::State& state);
    void __tostring(sdk::Material* material, aw::lua::State& state);
};
} // namespace aw::csgo::lua
