#pragma once
#include "class.hpp"
#include "../aw-core-x86/vector3.hpp"

namespace aw::lua {
class ClsVector3 : public Class<ClsVector3, Vector3, true> {
public:
    void Init(Context* owner) override;
    void Create(State& state);
    void __tostring(Vector3* value, State& state);
    void __unm(Vector3* value, State& state);
    void __add(Vector3* value, State& state);
    void __sub(Vector3* value, State& state);
    void __mul(Vector3* value, State& state);
    void __div(Vector3* value, State& state);
    void __eq(Vector3* value, State& state);
    void __lt(Vector3* value, State& state);
    void __le(Vector3* value, State& state);
    void Length(Vector3* value, State& state);
    void LengthSqr(Vector3* value, State& state);
    void Length2D(Vector3* value, State& state);
    void LengthSqr2D(Vector3* value, State& state);
    void Dot(Vector3* value, State& state);
    void Cross(Vector3* value, State& state);
    void Clear(Vector3* value, State& state);
    void Normalize(Vector3* value, State& state);
    void Right(Vector3* value, State& state);
    void Up(Vector3* value, State& state);
    void Angles(Vector3* value, State& state);
};
} // namespace aw::lua
