#include "vtable.hpp"
#include "../aw-core-x86/allocator.hpp"
#include "../aw-core-x86/thread.hpp"

#include <cstring>

namespace aw::hk {

void VTable::Hook(void* instance) {
    m_instance = static_cast<void***>(instance);
    void** vtable = *m_instance;
    while (!vtable) {
        ThreadSleep(100);
        vtable = *m_instance;
    }
    m_original = vtable;

    int count = 0;
    while (vtable[count] && IsMemoryExecutable(vtable[count])) {
        ++count;
    }

    // Preserve the RTTI CompleteObjectLocator pointer immediately preceding slot 0.
    auto** alloc = static_cast<void**>(MemAlloc(static_cast<unsigned int>(sizeof(void*) * (count + 1))));
    m_copy = alloc + 1;
    std::memcpy(alloc, m_original - 1, sizeof(void*) * (count + 1));
    *m_instance = m_copy;
}

void VTable::HookMethod(int index, void* hookFn, void** outOriginal) {
    if (outOriginal) {
        *outOriginal = m_original[index];
    }
    m_copy[index] = hookFn;
}

void VTable::Unhook(bool destroyOnly) {
    if (m_copy) {
        if (!destroyOnly && m_instance) {
            *m_instance = m_original;
        }
        MemFree(m_copy - 1);
        m_copy = nullptr;
    }
}

} // namespace aw::hk
