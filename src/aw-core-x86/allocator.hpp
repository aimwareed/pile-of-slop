#pragma once

#include <cstddef>

namespace aw {

void* MemAlloc(unsigned int size);
void MemFree(void* ptr);
void* MemRealloc(void* ptr, unsigned int size);
void* MemAlignedAlloc(unsigned int size, unsigned int alignment);
void MemAlignedFree(void* ptr);
bool IsMemoryExecutable(void* address);

} // namespace aw
