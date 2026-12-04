#include "cls_gameevent.hpp"

namespace aw::csgo::lua {
using aw::lua::State;

void ClsGameEvent::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "GameEvent";
    AddMethod<&ClsGameEvent::GetName>("GetName");
    AddMethod<&ClsGameEvent::GetString>("GetString");
    AddMethod<&ClsGameEvent::GetInt>("GetInt");
    AddMethod<&ClsGameEvent::GetFloat>("GetFloat");
}

void ClsGameEvent::GetName(sdk::GameEvent* event, State& state) {
    state.PushString(event->GetName());
}
void ClsGameEvent::GetString(sdk::GameEvent* event, State& state) {
    if (state.GetArgCount() >= 2) state.PushString(event->GetString(state.GetString(2).data(), ""));
}
void ClsGameEvent::GetInt(sdk::GameEvent* event, State& state) {
    if (state.GetArgCount() >= 2) state.PushInteger(event->GetInt(state.GetString(2).data(), 0));
}
void ClsGameEvent::GetFloat(sdk::GameEvent* event, State& state) {
    if (state.GetArgCount() >= 2) state.PushNumber(event->GetFloat(state.GetString(2).data(), 0.0f));
}
} // namespace aw::csgo::lua
