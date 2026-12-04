#pragma once
#include "class.hpp"
#include "../aw-core-x86/eulerangles.hpp"

namespace aw::lua {
class ClsEulerAngles : public Class<ClsEulerAngles, EulerAngles, true> {
public:
    void Init(Context* owner) override;
    void Create(State& state);
    void __tostring(EulerAngles* value, State& state);
    void __unm(EulerAngles* value, State& state);
    void __add(EulerAngles* value, State& state);
    void __sub(EulerAngles* value, State& state);
    void __mul(EulerAngles* value, State& state);
    void __div(EulerAngles* value, State& state);
    void __eq(EulerAngles* value, State& state);
    void __lt(EulerAngles* value, State& state);
    void __le(EulerAngles* value, State& state);
    void Clear(EulerAngles* value, State& state);
    void Normalize(EulerAngles* value, State& state);
    void Clamp(EulerAngles* value, State& state);
    void Forward(EulerAngles* value, State& state);
    void Right(EulerAngles* value, State& state);
    void Up(EulerAngles* value, State& state);
};
} // namespace aw::lua
