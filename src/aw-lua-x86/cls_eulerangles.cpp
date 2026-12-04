#include "cls_eulerangles.hpp"
#include "cls_vector3.hpp"
#include <fmt/format.h>
#include <lua.hpp>

template<>
struct fmt::formatter<aw::EulerAngles> : fmt::formatter<fmt::string_view> {
    template<class FormatContext>
    auto format(const aw::EulerAngles& value, FormatContext& context) const {
        return fmt::formatter<fmt::string_view>::format(value.ToString(), context);
    }
};

namespace aw::lua {
void ClsEulerAngles::Init(Context* owner) {
    Class::Init(owner);
    name = "EulerAngles";
    create = Constructor<&ClsEulerAngles::Create>;
    metamethods["__tostring"] = Method<ClsEulerAngles, &ClsEulerAngles::__tostring>;
    metamethods["__unm"] = Method<ClsEulerAngles, &ClsEulerAngles::__unm>;
    metamethods["__add"] = Method<ClsEulerAngles, &ClsEulerAngles::__add>;
    metamethods["__sub"] = Method<ClsEulerAngles, &ClsEulerAngles::__sub>;
    metamethods["__mul"] = Method<ClsEulerAngles, &ClsEulerAngles::__mul>;
    metamethods["__div"] = Method<ClsEulerAngles, &ClsEulerAngles::__div>;
    metamethods["__eq"] = Method<ClsEulerAngles, &ClsEulerAngles::__eq>;
    metamethods["__lt"] = Method<ClsEulerAngles, &ClsEulerAngles::__lt>;
    metamethods["__le"] = Method<ClsEulerAngles, &ClsEulerAngles::__le>;

    AddProperty<&EulerAngles::pitch>("x");
    AddProperty<&EulerAngles::yaw>("y");
    AddProperty<&EulerAngles::roll>("z");
    AddProperty<&EulerAngles::pitch>("pitch");
    AddProperty<&EulerAngles::yaw>("yaw");
    AddProperty<&EulerAngles::roll>("roll");

    AddMethod<&ClsEulerAngles::Clear>("Clear");
    AddMethod<&ClsEulerAngles::Normalize>("Normalize");
    AddMethod<&ClsEulerAngles::Clamp>("Clamp");
    AddMethod<&ClsEulerAngles::Forward>("Forward");
    AddMethod<&ClsEulerAngles::Right>("Right");
    AddMethod<&ClsEulerAngles::Up>("Up");
}

void ClsEulerAngles::Create(State& state) {
    EulerAngles value;
    if (state.GetArgCount() >= 3) {
        value.pitch = static_cast<float>(state.GetNumber(1));
        value.yaw = static_cast<float>(state.GetNumber(2));
        value.roll = static_cast<float>(state.GetNumber(3));
    }
    Push(state, value);
}

void ClsEulerAngles::__tostring(EulerAngles* value, State& state) {
    state.PushString(fmt::to_string(*value));
}

void ClsEulerAngles::__unm(EulerAngles* value, State& state) {
    Push(state, {-value->pitch, -value->yaw, -value->roll});
}

void ClsEulerAngles::__add(EulerAngles* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->pitch + other->pitch, value->yaw + other->yaw, value->roll + other->roll});
}

void ClsEulerAngles::__sub(EulerAngles* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->pitch - other->pitch, value->yaw - other->yaw, value->roll - other->roll});
}

void ClsEulerAngles::__mul(EulerAngles* value, State& state) {
    if (state.GetType(2) == LUA_TNUMBER) {
        const float scale = static_cast<float>(state.GetNumber(2));
        Push(state, {value->pitch * scale, value->yaw * scale, value->roll * scale});
        return;
    }
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->pitch * other->pitch, value->yaw * other->yaw, value->roll * other->roll});
}

void ClsEulerAngles::__div(EulerAngles* value, State& state) {
    if (state.GetType(2) == LUA_TNUMBER) {
        const float scale = static_cast<float>(1.0 / state.GetNumber(2));
        Push(state, {value->pitch * scale, value->yaw * scale, value->roll * scale});
        return;
    }
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    Push(state, {value->pitch / other->pitch, value->yaw / other->yaw, value->roll / other->roll});
}

void ClsEulerAngles::__eq(EulerAngles* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->pitch == other->pitch && value->yaw == other->yaw && value->roll == other->roll);
}

void ClsEulerAngles::__lt(EulerAngles* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->pitch < other->pitch && value->yaw < other->yaw && value->roll < other->roll);
}

void ClsEulerAngles::__le(EulerAngles* value, State& state) {
    const auto* other = Get(state.L(), state.GetRetCount() + 2);
    state.PushBoolean(value->pitch <= other->pitch && value->yaw <= other->yaw && value->roll <= other->roll);
}

void ClsEulerAngles::Clear(EulerAngles* value, State&) {
    value->Clear();
}

void ClsEulerAngles::Normalize(EulerAngles* value, State&) {
    value->Normalize();
}

void ClsEulerAngles::Clamp(EulerAngles* value, State&) {
    value->Clamp();
}

void ClsEulerAngles::Forward(EulerAngles* value, State& state) {
    ClsVector3::Push(state, value->Forward());
}

void ClsEulerAngles::Right(EulerAngles* value, State& state) {
    ClsVector3::Push(state, value->Right());
}

void ClsEulerAngles::Up(EulerAngles* value, State& state) {
    ClsVector3::Push(state, value->Up());
}
} // namespace aw::lua
