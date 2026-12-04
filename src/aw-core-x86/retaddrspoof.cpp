#include "retaddrspoof.hpp"
#include "processmodule.hpp"
#include "simplerandom.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winternl.h>

#include <cstdint>
#include <initializer_list>

extern "C" __declspec(dllimport) LONG NTAPI NtQueryVirtualMemory(
    HANDLE, PVOID, int, PVOID, SIZE_T, PSIZE_T);

namespace aw {
namespace {
unsigned int FindGadget(const unsigned char* base, unsigned int size) {
    SimpleRandomBase<SimpleRandomBase64> random;
    const int start = random.Int(0, static_cast<int>(size));
    if (!size) return 0;
    for (std::uint32_t offset = 0; offset < size; ++offset) {
        const auto index = (offset + static_cast<unsigned int>(start)) % (size - 1);
        if (base[index] == 0xff && base[index + 1] == 0x23)
            return static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(base + index));
    }
    return 0;
}
}

unsigned int RetAddrFindGadget(unsigned int base, unsigned int size) {
    return FindGadget(reinterpret_cast<const unsigned char*>(base), size);
}

unsigned int RetAddrFindGadgetModule(unsigned int moduleHash) {
    const auto base = GetModuleBase(moduleHash, false, false);
    unsigned int text = 0, size = 0;
    if (!GetModuleSection(base, 0xa21c1ea3, &text, &size, false)) return 0;
    return FindGadget(reinterpret_cast<const unsigned char*>(text), size);
}

unsigned int RetAddrFindGadget(unsigned int address, bool useFallback) {
    MEMORY_BASIC_INFORMATION region{};
    SIZE_T returned = 0;
    if (NtQueryVirtualMemory(reinterpret_cast<HANDLE>(static_cast<std::intptr_t>(-1)),
                             reinterpret_cast<void*>(static_cast<std::uintptr_t>(address)),
                             0, &region, sizeof(region), &returned) >= 0) {
        const auto result = FindGadget(static_cast<const unsigned char*>(region.BaseAddress),
                                       static_cast<unsigned int>(region.RegionSize));
        if (result) return result;
    }
    if (!useFallback) return 0;

    for (const unsigned int hash : {0x84c05e40u, 0x02489aabu, 0xc8a1bad8u, 0x4ff47378u}) {
        const auto result = RetAddrFindGadgetModule(hash);
        if (result) return result;
    }

    unsigned int text = 0, size = 0;
    const auto module = GetModuleBase(0x6ae69f02, false, false);
    if (GetModuleSection(module, 0xa21c1ea3, &text, &size, false)) {
        const auto result = FindGadget(reinterpret_cast<const unsigned char*>(text), size);
        if (result) return result;
    }

    const auto second = GetModuleBase(0xa7dc6e73, false, false);
    if (GetModuleSection(second, 0xa21c1ea3, &text, &size, false))
        return FindGadget(reinterpret_cast<const unsigned char*>(text), size);
    return 0;
}
}
