#pragma once
#include <cstddef>

namespace aw::csgo::sdk {
class MemAlloc {
public:
    struct VTable {
        void* slot0;
        void* (__thiscall *allocate)(MemAlloc*, std::size_t);
        void* slots2to4[3];
        void (__thiscall *free)(MemAlloc*, void*);
    };
    const VTable* vtable;
};

MemAlloc* GetMemAlloc();
} // namespace aw::csgo::sdk
