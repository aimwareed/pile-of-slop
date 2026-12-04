#pragma once
#include "typedobject.hpp"

namespace aw {
template<class T>
class Callback : public TypedObject<T, CallbackVars> {};
}
