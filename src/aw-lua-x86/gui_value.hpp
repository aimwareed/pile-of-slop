#pragma once
namespace aw::ui { class ObjectBase; }
namespace aw::lua {
class State;
void GetGuiValue(State& state, aw::ui::ObjectBase* object);
void SetGuiValue(State& state, aw::ui::ObjectBase* object);
} // namespace aw::lua
