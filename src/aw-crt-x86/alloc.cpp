#include "alloc.hpp"
#include "../aw-core-x86/allocator.hpp"

namespace aw::crt {

void* Malloc(std::size_t size) {
    return aw::MemAlloc(static_cast<unsigned int>(size));
}

void* Realloc(void* ptr, std::size_t size) {
    return aw::MemRealloc(ptr, static_cast<unsigned int>(size));
}

void Free(void* ptr) {
    aw::MemFree(ptr);
}

void* AlignedMalloc(std::size_t size, std::size_t alignment) {
    return aw::MemAlignedAlloc(static_cast<unsigned int>(size), static_cast<unsigned int>(alignment));
}

void AlignedFree(void* ptr) {
    aw::MemAlignedFree(ptr);
}

} // namespace aw::crt
