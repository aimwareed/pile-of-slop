#pragma once
#include "library.hpp"
#include "../aw-hk-x86/inputbase.hpp"

namespace aw::lua {
class LibInput : public Library<LibInput> {
public:
    void Init(Context* owner) override;
protected:
    void GetMousePos(State& state);
    void GetMouseWheelDelta(State& state);
    void IsButtonDown(State& state);
    void IsButtonPressed(State& state);
    void IsButtonReleased(State& state);
    hk::Button GetButtonArg(State& state, int index);
    hk::InputBase* input = nullptr;
};
} // namespace aw::lua
