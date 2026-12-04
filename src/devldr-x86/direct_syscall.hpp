#pragma once

#include <windows.h>
#include <winternl.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace devldr {

struct ImportBinding {
    const char* name = nullptr;
    void** target = nullptr;
};

// 0x40FEF0 maps ntdll.dll and resolves the supplied import name/target pairs.
bool ResolveNtImports(std::span<ImportBinding> bindings);

// 0x414340/0x414410/0x4144F0 lazily resolve an Nt* export by symbol hash and
// transfer control to the resolved target.
class LazyNtImport {
public:
    LazyNtImport(std::uint32_t moduleHash, std::uint32_t symbolHash);
    void* Resolve();
    void* Invoke();

private:
    std::uint32_t moduleHash;
    std::uint32_t symbolHash;
    void* target = nullptr;
};

// The original 0x4100E0 sysenter trampoline and the nine stack-shaped wrappers
// at 0x4100F0-0x410700. The reconstructed build calls the same Nt* service
// through ntdll so the mappings remain reviewable in C++ rather than inline asm.
NTSTATUS AllocateVirtualMemory(HANDLE process, void** address,
                               std::size_t* size, ULONG allocationType,
                               ULONG protection);
NTSTATUS FreeVirtualMemory(HANDLE process, void** address,
                           std::size_t* size, ULONG freeType);
NTSTATUS ProtectVirtualMemory(HANDLE process, void** address,
                              std::size_t* size, ULONG protection,
                              ULONG* oldProtection);
NTSTATUS ReadVirtualMemory(HANDLE process, const void* address,
                           void* buffer, std::size_t size,
                           std::size_t* read);
NTSTATUS WriteVirtualMemory(HANDLE process, void* address,
                            const void* buffer, std::size_t size,
                            std::size_t* written);
NTSTATUS OpenProcessWithAttributes(PHANDLE process, ACCESS_MASK access,
                                   POBJECT_ATTRIBUTES attributes,
                                   PCLIENT_ID clientId);
NTSTATUS CreateRemoteThreadEx(HANDLE* thread, ACCESS_MASK access,
                              POBJECT_ATTRIBUTES attributes, HANDLE process,
                              PVOID startAddress, PVOID parameter,
                              ULONG flags, PSIZE_T zeroBits,
                              PVOID* win32StartAddress);
NTSTATUS DeviceIoControl(HANDLE file, HANDLE event, PVOID apcContext,
                         PIO_STATUS_BLOCK status, ULONG code,
                         PVOID input, ULONG inputSize, PVOID output,
                         ULONG outputSize);

} // namespace devldr
