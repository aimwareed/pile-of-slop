#include "virtualmemory.h"

extern "C" {
__declspec(dllimport) LONG NTAPI NtAllocateVirtualMemory(HANDLE, PVOID*, ULONG_PTR, PSIZE_T, ULONG, ULONG);
__declspec(dllimport) LONG NTAPI NtFreeVirtualMemory(HANDLE, PVOID*, PSIZE_T, ULONG);
__declspec(dllimport) LONG NTAPI NtProtectVirtualMemory(HANDLE, PVOID*, PSIZE_T, ULONG, PULONG);
__declspec(dllimport) LONG NTAPI NtQueryVirtualMemory(HANDLE, PVOID, int, PVOID, SIZE_T, PSIZE_T);
}

namespace {
// All four calls in the image pass the current-process pseudo-handle.
const HANDLE currentProcess = reinterpret_cast<HANDLE>(static_cast<LONG_PTR>(-1));
}

LPVOID WINAPI aw_VirtualAlloc(LPVOID address, SIZE_T size, DWORD allocationType, DWORD protection) {
    const auto status = NtAllocateVirtualMemory(currentProcess, &address, 0, &size, allocationType, protection);
    return status >= 0 ? address : nullptr;
}

BOOL WINAPI aw_VirtualFree(LPVOID address, SIZE_T size, DWORD freeType) {
    return NtFreeVirtualMemory(currentProcess, &address, &size, freeType) >= 0;
}

BOOL WINAPI aw_VirtualProtect(LPVOID address, SIZE_T size, DWORD protection, PDWORD oldProtection) {
    return NtProtectVirtualMemory(currentProcess, &address, &size, protection, oldProtection) >= 0;
}

SIZE_T WINAPI aw_VirtualQuery(LPCVOID address, PMEMORY_BASIC_INFORMATION info, SIZE_T size) {
    constexpr int MemoryBasicInformation = 0;
    SIZE_T returned;
    const auto status = NtQueryVirtualMemory(currentProcess, const_cast<void*>(address), MemoryBasicInformation,
                                             info, size, &returned);
    return status >= 0 ? returned : 0;
}
