#pragma once
#include <string_view>

namespace aw::lua {

struct LuaJITString {
    explicit LuaJITString(const char* value);
    explicit LuaJITString(std::string_view value);
    unsigned int hash;
};

struct LuaJITStringHasher {
    std::size_t operator()(const LuaJITString& key) const noexcept { return key.hash; }
};

struct LuaJITStringEqual {
    bool operator()(const LuaJITString& left, const LuaJITString& right) const noexcept {
        return left.hash == right.hash;
    }
};

}
