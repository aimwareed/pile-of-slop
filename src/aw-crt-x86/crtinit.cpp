#include "crtinit.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>

#if defined(AW_PARTIAL_CRT) && defined(_MSC_VER)
extern "C" int __stdcall _CRT_INIT(void* module, unsigned long reason,
                                   void* reserved);
#endif

namespace aw { void ErrorHandler(const char* message); }

#if defined(_MSC_VER)
#include <corecrt_startup.h>

#pragma section(".awcrt$XCA", read)
#pragma section(".awcrt$XCZ", read)
#pragma section(".awcrt$XIA", read)
#pragma section(".awcrt$XIZ", read)

namespace {
__declspec(allocate(".awcrt$XCA")) constinit _PVFV cxxBegin[] = {nullptr};
__declspec(allocate(".awcrt$XCZ")) constinit _PVFV cxxEnd[] = {nullptr};
__declspec(allocate(".awcrt$XIA")) constinit _PIFV cBegin[] = {nullptr};
__declspec(allocate(".awcrt$XIZ")) constinit _PIFV cEnd[] = {nullptr};
}
#else
using CxxInitializer = void (__cdecl*)();
extern const unsigned char awCtorsBegin asm("aw_ctors_begin");
extern const unsigned char awCtorsEnd asm("aw_ctors_end");
#endif

namespace {
constinit INIT_ONCE globalInitializers = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK RunInitializers(PINIT_ONCE, PVOID, PVOID*) noexcept {
// #if defined(AW_PARTIAL_CRT) && defined(_MSC_VER)
//     HMODULE module = nullptr;
//     if (!GetModuleHandleExW(
//             GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
//                 GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
//             reinterpret_cast<LPCWSTR>(&RunInitializers), &module) ||
//         !_CRT_INIT(module, DLL_PROCESS_ATTACH, nullptr)) {
//         aw::ErrorHandler("standard CRT initializer failed");
//         return FALSE;
//     }
// #endif

#if defined(_MSC_VER)
    const auto cBeginAddress = reinterpret_cast<std::uintptr_t>(cBegin);
    const auto cEndAddress = reinterpret_cast<std::uintptr_t>(cEnd);
    for (auto slot = cBeginAddress; slot < cEndAddress;
         slot += sizeof(_PIFV)) {
        const auto initializer = *reinterpret_cast<const _PIFV*>(slot);
        if (initializer && initializer() != 0) {
            aw::ErrorHandler("C runtime initializer failed");
            return FALSE;
        }
    }

    const auto cxxBeginAddress =
        reinterpret_cast<std::uintptr_t>(cxxBegin);
    const auto cxxEndAddress = reinterpret_cast<std::uintptr_t>(cxxEnd);
    for (auto slot = cxxBeginAddress; slot < cxxEndAddress;
         slot += sizeof(_PVFV)) {
        const auto initializer = *reinterpret_cast<const _PVFV*>(slot);
        if (initializer) {
            initializer();
        }
    }
#else
    // MinGW walks its constructor list in reverse link order.
    const auto begin = reinterpret_cast<std::uintptr_t>(&awCtorsBegin);
    auto slot = reinterpret_cast<std::uintptr_t>(&awCtorsEnd);
    while (slot != begin) {
        slot -= sizeof(CxxInitializer);
        (*reinterpret_cast<const CxxInitializer*>(slot))();
    }
#endif
    return TRUE;
}
}

namespace aw::crt {
void RunGlobalInitializers() {
    if (!InitOnceExecuteOnce(&globalInitializers, RunInitializers, nullptr, nullptr)) {
        aw::ErrorHandler("C runtime initializer failed");
    }
}

void Initialize() { RunGlobalInitializers(); }
}
