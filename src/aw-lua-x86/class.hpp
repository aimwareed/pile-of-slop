#pragma once
#include "state.hpp"
#include "lj_utils.hpp"
#include <lua.hpp>
#include <map>
#include <new>
#include <type_traits>
#include <unordered_map>

namespace aw::lua {
class Context;
struct ClassProperty {
    void (*get)(void*, State&);
    void (*set)(void*, State&);
};

class ClassBase {
public:
    using CFunction = int (*)(lua_State*);
    ClassBase();
    virtual ~ClassBase();
    virtual void Init(Context* owner);
    void Commit();
protected:
    void* GetUserdata(lua_State* state, int index) const;
    void AttachMetatable(lua_State* state);
    void __index(void* object, State& state);
    void __newindex(void* object, State& state);
    void __metatable(void* object, State& state);
    Context* context = nullptr;
    lua_State* lua = nullptr;
    std::string name;
    CFunction create = nullptr;
    std::map<std::string, CFunction> metamethods;
    std::unordered_map<LuaJITString, ClassProperty, LuaJITStringHasher, LuaJITStringEqual> properties;
    std::unordered_map<LuaJITString, CFunction, LuaJITStringHasher, LuaJITStringEqual> methods;
    const void* metatable = nullptr;
};

template<class Derived, class T, bool Inline>
class Class : public ClassBase {
public:
    Class() { instance = this; }
    ~Class() override { instance = nullptr; }
    static Derived* GetInstance() { return static_cast<Derived*>(instance); }

    void Init(Context* owner) override {
        ClassBase::Init(owner);
        metamethods["__index"] = Method<Class, &Class::__index>;
        metamethods["__newindex"] = Method<Class, &Class::__newindex>;
        metamethods["__metatable"] = Method<Class, &Class::__metatable>;
    }

    T* Get(lua_State* lua, int index) {
        void* storage = GetUserdata(lua, index);
        if constexpr (Inline) return static_cast<T*>(storage);
        else return storage ? *static_cast<T**>(storage) : nullptr;
    }
    void __index(T* object, State& state) { ClassBase::__index(object, state); }
    void __newindex(T* object, State& state) { ClassBase::__newindex(object, state); }
    void __metatable(T* object, State& state) { ClassBase::__metatable(object, state); }
    template<class Owner, void (Owner::*fn)(T*, State&)>
    static int Method(lua_State* lua) {
        State state(lua);
        if (T* object = instance->Get(lua, 1))
            (static_cast<Owner*>(instance)->*fn)(object, state);
        return state.GetRetCount();
    }
    using Stored = std::conditional_t<Inline, T, T*>;
    static void Push(State& state, const Stored& value) {
        static_assert(std::is_trivially_destructible_v<Stored>);
        new (lua_newuserdata(state.L(), sizeof(Stored))) Stored(value);
        instance->AttachMetatable(state.L());
        state.SetRetCount(state.GetRetCount() + 1);
    }
protected:
    template<auto fn> static int Constructor(lua_State* lua) {
        State state(lua);
        (static_cast<Derived*>(instance)->*fn)(state);
        return state.GetRetCount();
    }
    template<auto member> static void GetProperty(void* object, State& state) {
        const auto& value = static_cast<T*>(object)->*member;
        using Value = std::remove_cvref_t<decltype(value)>;
        if constexpr (std::is_same_v<Value, std::string>) state.Push(std::string_view(value));
        else if constexpr (std::is_same_v<Value, bool>) state.PushBoolean(value);
        else if constexpr (std::is_integral_v<Value>) state.Push(static_cast<int>(value));
        else state.Push(value);
    }
    template<auto member, class Value> static void SetProperty(void* object, State& state) {
        auto& value = static_cast<T*>(object)->*member;
        if constexpr (std::is_integral_v<Value> && !std::is_same_v<Value, bool>)
            value = static_cast<Value>(state.Get<int>(3));
        else
            value = state.Get<Value>(3);
    }
    template<auto member> void AddProperty(const char* key) {
        using Value = std::remove_reference_t<decltype(std::declval<T&>().*member)>;
        properties[LuaJITString(key)] = {GetProperty<member>, SetProperty<member, Value>};
    }
    template<auto fn> void AddMethod(const char* key) { methods[LuaJITString(key)] = Method<Derived, fn>; }
    template<class ObjectClass, auto member> void AddObjectProperty(const char* key) {
        properties[LuaJITString(key)] = {
            [](void* object, State& state) { ObjectClass::Push(state, static_cast<T*>(object)->*member); },
            [](void* object, State& state) {
                if (auto* value = ObjectClass::GetInstance()->Get(state.L(), state.GetRetCount() + 3))
                    static_cast<T*>(object)->*member = *value;
            }
        };
    }
    template<auto get, auto set> void AddProperty(const char* key) {
        properties[LuaJITString(key)] = {
            [](void* object, State& state) { get(static_cast<T*>(object), state); },
            [](void* object, State& state) { set(static_cast<T*>(object), state); }
        };
    }
private:
    static inline Class* instance = nullptr;
};
} // namespace aw::lua
