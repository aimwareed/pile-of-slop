#include "lj_utils.hpp"
#include "../aw-core-x86/fnv.hpp"

namespace aw::lua {

LuaJITString::LuaJITString(const char* value) : LuaJITString(std::string_view(value)) {}

LuaJITString::LuaJITString(std::string_view value)
    : hash(aw::FnvHash(value.data(), static_cast<int>(value.size()))) {}

}
