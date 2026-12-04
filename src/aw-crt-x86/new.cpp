#include "../aw-core-x86/memhook.hpp"
#include <new>

void* operator new(std::size_t size) { return aw_malloc(size); }
void* operator new(std::size_t size, std::align_val_t alignment) {
    return aw_aligned_malloc(size, static_cast<std::size_t>(alignment));
}
void operator delete(void* block) noexcept { aw_free(block); }
void operator delete(void* block, std::size_t) noexcept { aw_free(block); }
void operator delete(void* block, std::size_t, std::align_val_t) noexcept { aw_aligned_free(block); }
void* operator new(std::size_t size, const std::nothrow_t&) noexcept {
    return aw_malloc(size);
}
void* operator new(std::size_t size, std::align_val_t alignment,
                   const std::nothrow_t&) noexcept {
    return aw_aligned_malloc(size, static_cast<std::size_t>(alignment));
}
void operator delete(void* block, const std::nothrow_t&) noexcept {
    aw_free(block);
}
void operator delete(void* block, std::align_val_t) noexcept {
    aw_aligned_free(block);
}
void operator delete(void* block, std::align_val_t,
                     const std::nothrow_t&) noexcept {
    aw_aligned_free(block);
}
void* operator new[](std::size_t size) { return aw_malloc(size); }
void* operator new[](std::size_t size, std::align_val_t alignment) {
    return aw_aligned_malloc(size, static_cast<std::size_t>(alignment));
}
void* operator new[](std::size_t size, const std::nothrow_t&) noexcept {
    return aw_malloc(size);
}
void* operator new[](std::size_t size, std::align_val_t alignment,
                     const std::nothrow_t&) noexcept {
    return aw_aligned_malloc(size, static_cast<std::size_t>(alignment));
}
void operator delete[](void* block) noexcept { aw_free(block); }
void operator delete[](void* block, std::size_t) noexcept { aw_free(block); }
void operator delete[](void* block, std::align_val_t) noexcept {
    aw_aligned_free(block);
}
void operator delete[](void* block, std::size_t, std::align_val_t) noexcept {
    aw_aligned_free(block);
}
void operator delete[](void* block, const std::nothrow_t&) noexcept {
    aw_free(block);
}
void operator delete[](void* block, std::align_val_t,
                       const std::nothrow_t&) noexcept {
    aw_aligned_free(block);
}
