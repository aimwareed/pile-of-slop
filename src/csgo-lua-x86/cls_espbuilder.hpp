#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-x86/esp_builder.hpp"

namespace aw::csgo::lua {
class ClsEspBuilder : public aw::lua::Class<ClsEspBuilder, mod::EspBuilder, false> {
public:
    void Init(aw::lua::Context* owner) override;
    void Reset();
protected:
    void AddBar(mod::EspBuilder* builder, aw::lua::State& state, cheat::EspPosition position);
private:
    void AddText(mod::EspBuilder* builder, aw::lua::State& state, cheat::EspPosition position);
    void AddIcon(mod::EspBuilder* builder, aw::lua::State& state, cheat::EspPosition position);
    void Color(mod::EspBuilder* builder, aw::lua::State& state);
    void GetEntity(mod::EspBuilder* builder, aw::lua::State& state);
    void GetRect(mod::EspBuilder* builder, aw::lua::State& state);
    void AddTextTop(mod::EspBuilder* builder, aw::lua::State& state);
    void AddTextBottom(mod::EspBuilder* builder, aw::lua::State& state);
    void AddTextLeft(mod::EspBuilder* builder, aw::lua::State& state);
    void AddTextRight(mod::EspBuilder* builder, aw::lua::State& state);
    void AddBarTop(mod::EspBuilder* builder, aw::lua::State& state);
    void AddBarBottom(mod::EspBuilder* builder, aw::lua::State& state);
    void AddBarLeft(mod::EspBuilder* builder, aw::lua::State& state);
    void AddBarRight(mod::EspBuilder* builder, aw::lua::State& state);
    void AddIconTop(mod::EspBuilder* builder, aw::lua::State& state);
    void AddIconBottom(mod::EspBuilder* builder, aw::lua::State& state);
    void AddIconLeft(mod::EspBuilder* builder, aw::lua::State& state);
    void AddIconRight(mod::EspBuilder* builder, aw::lua::State& state);
    gfx::Color color{255, 255, 255, 255};
};
}
