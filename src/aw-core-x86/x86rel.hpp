#pragma once

#include <cstdint>

namespace aw {

inline unsigned int GetCallAddress(unsigned int callInsnAddr) {
    const int32_t rel = *reinterpret_cast<const int32_t*>(static_cast<uintptr_t>(callInsnAddr) + 1);
    return static_cast<unsigned int>(static_cast<int32_t>(callInsnAddr) + rel + 5);
}

} // namespace aw
