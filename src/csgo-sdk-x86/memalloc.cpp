#include "memalloc.hpp"
#include "../aw-core-x86/processmodule.hpp"

namespace aw::csgo::sdk {
MemAlloc* GetMemAlloc() {
    static MemAlloc* allocator;
    if (!allocator) {
        const auto module = GetModuleBase(0x38d8f8c0, false, true); // tier0.dll
        allocator = *reinterpret_cast<MemAlloc**>(GetModuleExport(module, 0x16d8c831, true)); // g_pMemAlloc
    }
    return allocator;
}
} // namespace aw::csgo::sdk
