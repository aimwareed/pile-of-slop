#pragma once
#include <cstddef>

extern "C" {
void* __cdecl aw_malloc(std::size_t size);
void* __cdecl aw_realloc(void* block, std::size_t size);
void __cdecl aw_free(void* block);
void* __cdecl aw_aligned_malloc(std::size_t size, std::size_t alignment);
void __cdecl aw_aligned_free(void* block);
}
