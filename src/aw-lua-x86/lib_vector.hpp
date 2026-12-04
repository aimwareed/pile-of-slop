#pragma once
#include "library.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::lua {
Vector3 LuaPopVector(State& state, int index);
void LuaPushVector(State& state, const Vector3& value);
void LuaVectorOperation(State& state, Vector3 (*op)(const Vector3&, const Vector3&));

class LibVector : public Library<LibVector> {
public:
    void Init(Context* owner) override;
protected:
    void Add(State& state);
    void Subtract(State& state);
    void Multiply(State& state);
    void Divide(State& state);
    void Length(State& state);
    void LengthSqr(State& state);
    void Distance(State& state);
    void Normalize(State& state);
    void Angles(State& state);
    void AngleForward(State& state);
    void AngleRight(State& state);
    void AngleUp(State& state);
    void AngleNormalize(State& state);
};
} // namespace aw::lua
