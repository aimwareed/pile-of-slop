#pragma once
#include "state.hpp"
#include <type_traits>

namespace aw::lua {
template<class T> struct StackClass;

template<class T, class = void>
class Stack {
    using Binding = typename StackClass<T>::type;
public:
    void Push(State& state, T* value) {
        if constexpr (std::is_pointer_v<typename Binding::Stored>) Binding::Push(state, value);
        else Binding::Push(state, *value);
    }
};

template<class T> void State::Push(T* value) {
    Stack<T>{}.Push(*this, value);
}

template<class T> T* State::GetPtr(int index) {
    using Binding = typename StackClass<T>::type;
    return Binding::GetInstance()->Get(L(), index + GetRetCount());
}
} // namespace aw::lua
