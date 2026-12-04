#pragma once
#include <cstddef>

namespace aw {
template<class T>
struct RawHasher {
    constexpr std::size_t operator()(T key) const noexcept {
        return static_cast<std::size_t>(key);
    }
};
}
