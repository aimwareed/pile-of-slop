#pragma once

#include <cstddef>

namespace aw::crt {

void* Malloc(std::size_t size);
void* Realloc(void* ptr, std::size_t size);
void Free(void* ptr);
void* AlignedMalloc(std::size_t size, std::size_t alignment);
void AlignedFree(void* ptr);

} // namespace aw::crt
