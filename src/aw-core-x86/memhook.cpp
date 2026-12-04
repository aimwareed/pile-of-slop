#include "memhook.hpp"
#include "allocator.hpp"
#include "../aw-crt-x86/exception.hpp"

extern "C" void* __cdecl aw_malloc(std::size_t size) {
    if (auto* block = aw::MemAlloc(size)) return block;
    std::_Xbad_alloc();
}
extern "C" void* __cdecl aw_realloc(void* block, std::size_t size) {
    auto* resized = aw::MemRealloc(block, size);
    if (!resized && size) std::_Xbad_alloc();
    return resized;
}
extern "C" void __cdecl aw_free(void* block) { aw::MemFree(block); }

extern "C" void* __cdecl aw_aligned_malloc(std::size_t size, std::size_t alignment) {
    if (auto* block = aw::MemAlignedAlloc(size, alignment)) return block;
    std::_Xbad_alloc();
}
extern "C" void __cdecl aw_aligned_free(void* block) { aw::MemAlignedFree(block); }
