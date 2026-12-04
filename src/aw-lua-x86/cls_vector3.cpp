#include "cls_vector3.hpp"
#include "cls_eulerangles.hpp"
#include <fmt/format.h>
#include <lua.hpp>

template<>
struct fmt::formatter<aw::Vector3> : fmt::formatter<fmt::string_view> {
    template<class FormatContext>
    auto format(const aw::Vector3& value, FormatContext& context) const {
        return fmt::formatter<fmt::string_view>::format(value.ToString(), context);
    }
};

namespace aw::lua {
void ClsVector3::Init(Context* owner) {
    Class::Init(owner);
    name = "Vector3";
    create = Constructor<&ClsVector3::Create>;
    metamethods["__tostring"] = Method<ClsVector3, &ClsVector3::__tostring>;
    metamethods["__unm"] = Method<ClsVector3, &ClsVector3::__unm>;
    metamethods["__add"] = Method<ClsVector3, &ClsVector3::__add>;
    metamethods["__sub"] = Method<ClsVector3, &ClsVector3::__sub>;
    metamethods["__mul"] = Method<ClsVector3, &ClsVector3::__mul>;
    metamethods["__div"] = Method<ClsVector3, &ClsVector3::__div>;
    metamethods["__eq"] = Method<ClsVector3, &ClsVector3::__eq>;
    metamethods["__lt"] = Method<ClsVector3, &ClsVector3::__lt>;
    metamethods["__le"] = Method<ClsVector3, &ClsVector3::__le>;

    AddProperty<&Vector3::x>("x");
    AddProperty<&Vector3::y>("y");
    AddProperty<&Vector3::z>("z");

    AddMethod<&ClsVector3::Length>("Length");
    AddMethod<&ClsVector3::LengthSqr>("LengthSqr");
    AddMethod<&ClsVector3::Length2D>("Length2D");
    AddMethod<&ClsVector3::LengthSqr2D>("LengthSqr2D");
    AddMethod<&ClsVector3::Dot>("Dot");
    AddMethod<&ClsVector3::Cross>("Cross");
    AddMethod<&ClsVector3::Clear>("Clear");
    AddMethod<&ClsVector3::Normalize>("Normalize");
    AddMethod<&ClsVector3::Right>("Right");
    AddMethod<&ClsVector3::Up>("Up");
    AddMethod<&ClsVector3::Angles>("Angles");
}

void ClsVector3::Create(State& state) {
    Vector3 value;
    if (state.GetArgCount() >= 3) {
        value.x = static_cast<float>(state.GetNumber(1));
        value.y = static_cast<float>(state.GetNumber(2));
        value.z = static_cast<float>(state.GetNumber(3));
    }
    state.Push(&value);
}

void ClsVector3::__tostring(Vector3* value, State& state) {
    state.PushString(fmt::to_string(*value));
}

void ClsVector3::__unm(Vector3* value, State& state) {
    Push(state, {-value->x, -value->y, -value->z});
}

void ClsVector3::__add(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->x + other->x, value->y + other->y, value->z + other->z});
}

void ClsVector3::__sub(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->x - other->x, value->y - other->y, value->z - other->z});
}

void ClsVector3::__mul(Vector3* value, State& state) {
    if (state.GetType(2) == LUA_TNUMBER) {
        const float scale = static_cast<float>(state.GetNumber(2));
        Push(state, {value->x * scale, value->y * scale, value->z * scale});
        return;
    }
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->x * other->x, value->y * other->y, value->z * other->z});
}

void ClsVector3::__div(Vector3* value, State& state) {
    if (state.GetType(2) == LUA_TNUMBER) {
        const float scale = static_cast<float>(1.0 / state.GetNumber(2));
        Push(state, {value->x * scale, value->y * scale, value->z * scale});
        return;
    }
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->x / other->x, value->y / other->y, value->z / other->z});
}

void ClsVector3::__eq(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->x == other->x && value->y == other->y && value->z == other->z);
}

void ClsVector3::__lt(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->x < other->x && value->y < other->y && value->z < other->z);
}

void ClsVector3::__le(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->x <= other->x && value->y <= other->y && value->z <= other->z);
}

void ClsVector3::Length(Vector3* value, State& state) {
    state.PushNumber(value->Length());
}

void ClsVector3::LengthSqr(Vector3* value, State& state) {
    state.PushNumber(value->LengthSqr());
}

void ClsVector3::Length2D(Vector3* value, State& state) {
    state.PushNumber(value->Length2D());
}

void ClsVector3::LengthSqr2D(Vector3* value, State& state) {
    state.PushNumber(value->LengthSqr2D());
}

void ClsVector3::Dot(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushNumber(value->Dot(*other));
}

void ClsVector3::Cross(Vector3* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, value->Cross(*other));
}

void ClsVector3::Clear(Vector3* value, State&) {
    *value = {};
}

void ClsVector3::Normalize(Vector3* value, State&) {
    *value = value->Normalized();
}

void ClsVector3::Right(Vector3* value, State& state) {
    ClsVector3::Push(state, value->Right());
}

void ClsVector3::Up(Vector3* value, State& state) {
    ClsVector3::Push(state, value->Up());
}

void ClsVector3::Angles(Vector3* value, State& state) {
    ClsEulerAngles::Push(state, value->Angles());
}
} // namespace aw::lua
