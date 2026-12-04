#include "ntdll.hpp"
#include "../aw-core-x86/retaddrspoof.hpp"
#include "../aw-core-x86/processmodule.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winternl.h>

#include <cstdint>

namespace aw {
namespace {
#if defined(_M_IX86) || defined(__i386__)
__attribute__((naked))
#endif
void SpoofReturnVoidContinuation() {
#if defined(_M_IX86) || defined(__i386__)
    __asm__ volatile(
        "movl 4(%%ebx), %%edx\n\t"
        "movl 8(%%ebx), %%ebx\n\t"
        "jmp *%%edx"
        : : : "memory");
#endif
}

#if defined(_M_IX86) || defined(__i386__)
__attribute__((naked))
#endif
void SpoofReturnUnicodeContinuation() {
#if defined(_M_IX86) || defined(__i386__)
    __asm__ volatile(
        "movl 4(%%ebx), %%edx\n\t"
        "movl 8(%%ebx), %%ebx\n\t"
        "jmp *%%edx"
        : : : "memory");
#endif
}

#if defined(_M_IX86) || defined(__i386__)
template<class... Args>
__attribute__((fastcall, naked))
long RetAddrSpoofStdCall(void* target, SpoofContext&, Args...) {
    if constexpr (sizeof...(Args) == 1) {
        __asm__ volatile(
            "movl %%ebx, 8(%%edx)\n\t"
            "movl %%edx, %%ebx\n\t"
            "movl (%%esp), %%edx\n\t"
            "movl %%edx, 4(%%ebx)\n\t"
            "movl (%%ebx), %%edx\n\t"
            "movl %%edx, (%%esp)\n\t"
            "movl %c0, %%edx\n\t"
            "movl %%edx, (%%ebx)\n\t"
            "jmp *%%ecx"
            : : "i"(&SpoofReturnVoidContinuation) : "memory");
    } else {
        __asm__ volatile(
            "movl %%ebx, 8(%%edx)\n\t"
            "movl %%edx, %%ebx\n\t"
            "movl (%%esp), %%edx\n\t"
            "movl %%edx, 4(%%ebx)\n\t"
            "movl (%%ebx), %%edx\n\t"
            "movl %%edx, (%%esp)\n\t"
            "movl %c0, %%edx\n\t"
            "movl %%edx, (%%ebx)\n\t"
            "jmp *%%ecx"
            : : "i"(&SpoofReturnUnicodeContinuation) : "memory");
    }
}
#endif
}

SpoofImport::SpoofImport(unsigned int moduleHash, unsigned int exportHash) {
    const auto module = GetModuleBase(moduleHash, false, true);
    target = reinterpret_cast<void*>(GetModuleExport(module, exportHash, true));
    gadget = reinterpret_cast<void*>(RetAddrFindGadget(
        static_cast<unsigned int>(reinterpret_cast<std::uintptr_t>(target)), true));
}

long __stdcall SpoofImport::Call(void* argument) {
    SpoofContext context{gadget, nullptr, 0};
    return RetAddrSpoofStdCall(target, context, argument);
}

long __stdcall SpoofImport::Call(const wchar_t* searchPath, unsigned long* flags,
                                 const _UNICODE_STRING* moduleName, void** moduleHandle) {
    SpoofContext context{gadget, nullptr, 0};
    return RetAddrSpoofStdCall(target, context, searchPath, flags, moduleName, moduleHandle);
}
}

extern "C" __stdcall long aw_LdrLoadDll(const wchar_t* searchPath, unsigned long* flags,
                                         const _UNICODE_STRING* moduleName, void** moduleHandle) {
    static aw::SpoofImport loadDll(0x84c05e40, 0x183679f2);
    return loadDll.Call(searchPath, flags, moduleName, moduleHandle);
}

extern "C" __stdcall long aw_LdrUnloadDll(void* moduleHandle) {
    static aw::SpoofImport unloadDll(0x84c05e40, 0xfed4b3c2);
    return unloadDll.Call(moduleHandle);
}
