#include "allocator.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <cstdlib>

namespace aw {

void* MemAlloc(unsigned int size) {
    return std::malloc(size);
}

void MemFree(void* ptr) {
    if (ptr) {
        std::free(ptr);
    }
}

void* MemRealloc(void* ptr, unsigned int size) {
    return std::realloc(ptr, size);
}

void* MemAlignedAlloc(unsigned int size, unsigned int alignment) {
    void* raw = std::malloc(static_cast<size_t>(size) + alignment + sizeof(void*) - 1);
    if (!raw) {
        return nullptr;
    }
    const uintptr_t aligned = (reinterpret_cast<uintptr_t>(raw) + alignment + sizeof(void*) - 1) & ~static_cast<uintptr_t>(alignment - 1);
    reinterpret_cast<void**>(aligned)[-1] = raw;
    return reinterpret_cast<void*>(aligned);
}

void MemAlignedFree(void* ptr) {
    if (ptr) {
        MemFree(reinterpret_cast<void**>(ptr)[-1]);
    }
}

bool IsMemoryExecutable(void* address) {
    MEMORY_BASIC_INFORMATION mbi{};
    if (VirtualQuery(address, &mbi, sizeof(mbi)) == 0) {
        return false;
    }
    return mbi.Protect != 0 && (mbi.Protect & 0xF0u) != 0;
}

} // namespace aw
