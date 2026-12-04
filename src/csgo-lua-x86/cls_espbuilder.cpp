#include "cls_espbuilder.hpp"
#include "../aw-lua-x86/cls_texture.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"

namespace aw::csgo::lua {
using aw::lua::State;
using cheat::EspPosition;
using mod::EspBuilder;
class ClsEntity;

void ClsEspBuilder::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "EspBuilder";
    AddMethod<&ClsEspBuilder::Color>("Color");
    AddMethod<&ClsEspBuilder::GetEntity>("GetEntity");
    AddMethod<&ClsEspBuilder::GetRect>("GetRect");
    AddMethod<&ClsEspBuilder::AddTextTop>("AddTextTop");
    AddMethod<&ClsEspBuilder::AddTextBottom>("AddTextBottom");
    AddMethod<&ClsEspBuilder::AddTextLeft>("AddTextLeft");
    AddMethod<&ClsEspBuilder::AddTextRight>("AddTextRight");
    AddMethod<&ClsEspBuilder::AddBarTop>("AddBarTop");
    AddMethod<&ClsEspBuilder::AddBarBottom>("AddBarBottom");
    AddMethod<&ClsEspBuilder::AddBarLeft>("AddBarLeft");
    AddMethod<&ClsEspBuilder::AddBarRight>("AddBarRight");
    AddMethod<&ClsEspBuilder::AddIconTop>("AddIconTop");
    AddMethod<&ClsEspBuilder::AddIconBottom>("AddIconBottom");
    AddMethod<&ClsEspBuilder::AddIconLeft>("AddIconLeft");
    AddMethod<&ClsEspBuilder::AddIconRight>("AddIconRight");
}
void ClsEspBuilder::Reset() { color = {255, 255, 255, 255}; }
void ClsEspBuilder::Color(EspBuilder*, State& state) {
    if (state.GetArgCount() < 4) return;
    color.r = static_cast<uint8_t>(state.GetInteger(2));
    color.g = static_cast<uint8_t>(state.GetInteger(3));
    color.b = static_cast<uint8_t>(state.GetInteger(4));
    color.a = state.GetArgCount() >= 5 ? static_cast<uint8_t>(state.GetInteger(5)) : 255;
}
void ClsEspBuilder::GetEntity(EspBuilder* builder, State& state) {
    aw::lua::Class<ClsEntity, sdk::BaseHandle, true>::Push(state, builder->entity->GetRefEHandle());
}
void ClsEspBuilder::GetRect(EspBuilder* builder, State& state) {
    for (float edge : builder->GetBox()) state.PushNumber(edge);
}
void ClsEspBuilder::AddBar(EspBuilder* builder, State& state, EspPosition position) {
    if (state.GetArgCount() < 2) return;
    int label = state.GetArgCount() >= 3 ? state.GetInteger(3) : -1;
    builder->DrawBar(static_cast<float>(state.GetNumber(2)), label, position, color, color);
}
void ClsEspBuilder::AddText(EspBuilder* builder, State& state, EspPosition position) {
    if (state.GetArgCount() >= 2) {
        const char* text = state.GetString(2).data();
        builder->DrawText(text ? text : "", position, color);
    }
}
void ClsEspBuilder::AddIcon(EspBuilder* builder, State& state, EspPosition position) {
    if (state.GetArgCount() < 2) return;
    auto* texture = aw::lua::ClsTexture::GetInstance()->Get(state.L(), state.GetRetCount() + 2);
    if (texture) builder->DrawIcon(texture, texture->GetWidth(), texture->GetHeight(), position, color);
}

void ClsEspBuilder::AddTextTop(EspBuilder* builder, State& state) {
    AddText(builder, state, EspPosition::Top);
}
void ClsEspBuilder::AddTextBottom(EspBuilder* builder, State& state) {
    AddText(builder, state, EspPosition::Bottom);
}
void ClsEspBuilder::AddTextLeft(EspBuilder* builder, State& state) {
    AddText(builder, state, EspPosition::Left);
}
void ClsEspBuilder::AddTextRight(EspBuilder* builder, State& state) {
    AddText(builder, state, EspPosition::Right);
}

void ClsEspBuilder::AddBarTop(EspBuilder* builder, State& state) {
    AddBar(builder, state, EspPosition::Top);
}
void ClsEspBuilder::AddBarBottom(EspBuilder* builder, State& state) {
    AddBar(builder, state, EspPosition::Bottom);
}
void ClsEspBuilder::AddBarLeft(EspBuilder* builder, State& state) {
    AddBar(builder, state, EspPosition::Left);
}
void ClsEspBuilder::AddBarRight(EspBuilder* builder, State& state) {
    AddBar(builder, state, EspPosition::Right);
}

void ClsEspBuilder::AddIconTop(EspBuilder* builder, State& state) {
    AddIcon(builder, state, EspPosition::Top);
}
void ClsEspBuilder::AddIconBottom(EspBuilder* builder, State& state) {
    AddIcon(builder, state, EspPosition::Bottom);
}
void ClsEspBuilder::AddIconLeft(EspBuilder* builder, State& state) {
    AddIcon(builder, state, EspPosition::Left);
}
void ClsEspBuilder::AddIconRight(EspBuilder* builder, State& state) {
    AddIcon(builder, state, EspPosition::Right);
}
}
