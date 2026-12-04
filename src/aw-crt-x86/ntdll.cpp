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
#if defined(_MSC_VER) && defined(_M_IX86)
__declspec(naked) void SpoofReturnVoidContinuation() {
    __asm {
        mov edx, [ebx + 4]
        mov ebx, [ebx + 8]
        jmp edx
    }
}

__declspec(naked) void SpoofReturnUnicodeContinuation() {
    __asm {
        mov edx, [ebx + 4]
        mov ebx, [ebx + 8]
        jmp edx
    }
}

__declspec(naked) long __fastcall RetAddrSpoofStdCall(void* target, SpoofContext&, void* argument) {
    __asm {
        mov [edx + 8], ebx
        mov ebx, edx
        mov edx, [esp]
        mov [ebx + 4], edx
        mov edx, [ebx]
        mov [esp], edx
        mov edx, offset SpoofReturnVoidContinuation
        mov [ebx], edx
        jmp ecx
    }
}

__declspec(naked) long __fastcall RetAddrSpoofStdCall(void* target, SpoofContext&,
                                                      const wchar_t* searchPath, unsigned long* flags,
                                                      const _UNICODE_STRING* moduleName, void** moduleHandle) {
    __asm {
        mov [edx + 8], ebx
        mov ebx, edx
        mov edx, [esp]
        mov [ebx + 4], edx
        mov edx, [ebx]
        mov [esp], edx
        mov edx, offset SpoofReturnUnicodeContinuation
        mov [ebx], edx
        jmp ecx
    }
}
#elif defined(__i386__)
__attribute__((naked))
void SpoofReturnVoidContinuation() {
    __asm__ volatile(
        "movl 4(%%ebx), %%edx\n\t"
        "movl 8(%%ebx), %%ebx\n\t"
        "jmp *%%edx"
        : : : "memory");
}

__attribute__((naked))
void SpoofReturnUnicodeContinuation() {
    __asm__ volatile(
        "movl 4(%%ebx), %%edx\n\t"
        "movl 8(%%ebx), %%ebx\n\t"
        "jmp *%%edx"
        : : : "memory");
}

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

extern "C" long __stdcall aw_LdrLoadDll(const wchar_t* searchPath, unsigned long* flags,
                                         const _UNICODE_STRING* moduleName, void** moduleHandle) {
    static aw::SpoofImport loadDll(0x84c05e40, 0x183679f2);
    return loadDll.Call(searchPath, flags, moduleName, moduleHandle);
}

extern "C" long __stdcall aw_LdrUnloadDll(void* moduleHandle) {
    static aw::SpoofImport unloadDll(0x84c05e40, 0xfed4b3c2);
    return unloadDll.Call(moduleHandle);
}
