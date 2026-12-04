#include "lib_input.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include <lua.hpp>

namespace aw::lua {
void LibInput::Init(Context* owner) {
    LibraryBase::Init(owner);
    input = GetModuleMgr()->FindModule<hk::InputBase>(true);
    BeginTable("input");
    AddCFunction("GetMousePos", BindThunk<&LibInput::GetMousePos>);
    AddCFunction("GetMouseWheelDelta", BindThunk<&LibInput::GetMouseWheelDelta>);
    AddCFunction("IsButtonDown", BindThunk<&LibInput::IsButtonDown>);
    AddCFunction("IsButtonPressed", BindThunk<&LibInput::IsButtonPressed>);
    AddCFunction("IsButtonReleased", BindThunk<&LibInput::IsButtonReleased>);
    EndTable();
}

hk::Button LibInput::GetButtonArg(State& state, int index) {
    if (state.GetType(index) == LUA_TSTRING) {
        const auto button = input->GetButton(state.GetString(index).data());
        if (button != hk::Button::None) return button;
    } else {
        const int button = state.GetInteger(index);
        if (button > 0 && button < 256) return static_cast<hk::Button>(button);
    }
    state.Error("unknown button");
    return hk::Button::None;
}

void LibInput::GetMousePos(State& state) {
    int x, y;
    input->GetMousePos(&x, &y);
    state.PushInteger(x);
    state.PushInteger(y);
}

void LibInput::GetMouseWheelDelta(State& state) { state.PushNumber(input->GetScrollDelta()); }

void LibInput::IsButtonDown(State& state) { state.PushBoolean(input->IsButtonDown(GetButtonArg(state, 1))); }
void LibInput::IsButtonPressed(State& state) { state.PushBoolean(input->IsButtonPressed(GetButtonArg(state, 1))); }
void LibInput::IsButtonReleased(State& state) { state.PushBoolean(input->IsButtonReleased(GetButtonArg(state, 1))); }
} // namespace aw::lua
