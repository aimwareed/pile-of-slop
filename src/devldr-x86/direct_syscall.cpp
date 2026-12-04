#include "direct_syscall.hpp"

#include "../aw-core-x86/crc32.hpp"
#include "process_query.hpp"

extern "C" {
__declspec(dllimport) NTSTATUS NTAPI NtAllocateVirtualMemory(
    HANDLE, PVOID*, ULONG_PTR, PSIZE_T, ULONG, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtFreeVirtualMemory(
    HANDLE, PVOID*, PSIZE_T, ULONG);
__declspec(dllimport) NTSTATUS NTAPI NtProtectVirtualMemory(
    HANDLE, PVOID*, PSIZE_T, ULONG, PULONG);
__declspec(dllimport) NTSTATUS NTAPI NtReadVirtualMemory(
    HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
__declspec(dllimport) NTSTATUS NTAPI NtWriteVirtualMemory(
    HANDLE, PVOID, PVOID, SIZE_T, PSIZE_T);
__declspec(dllimport) NTSTATUS NTAPI NtOpenProcess(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, CLIENT_ID*);
__declspec(dllimport) NTSTATUS NTAPI NtCreateThreadEx(
    PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, HANDLE, PVOID, PVOID,
    ULONG, SIZE_T, SIZE_T, SIZE_T, PVOID);
// __declspec(dllimport) NTSTATUS NTAPI NtDeviceIoControlFile(
//     HANDLE, HANDLE, PIO_APC_ROUTINE, PVOID, PIO_STATUS_BLOCK, ULONG, PVOID, ULONG,
//     PVOID, ULONG);
}

namespace devldr {

bool ResolveNtImports(std::span<ImportBinding> bindings) {
    const HMODULE module = GetModuleHandleW(L"ntdll.dll");
    if (!module) {
        return false;
    }
    for (auto& binding : bindings) {
        if (!binding.name || !binding.target) {
            return false;
        }
        void* resolved = reinterpret_cast<void*>(
            GetProcAddress(module, binding.name));
        if (!resolved) {
            return false;
        }
        *binding.target = resolved;
    }
    return true;
}

LazyNtImport::LazyNtImport(std::uint32_t moduleNameHash,
                           std::uint32_t symbolNameHash)
    : moduleHash(moduleNameHash), symbolHash(symbolNameHash) {}

void* LazyNtImport::Resolve() {
    if (target) {
        return target;
    }
    const HMODULE module = GetModuleHandleW(L"ntdll.dll");
    if (!module) {
        return nullptr;
    }
    const auto* base = reinterpret_cast<const std::byte*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(
        base + dos->e_lfanew);
    const auto& directory =
        nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!directory.VirtualAddress || !directory.Size) {
        return nullptr;
    }
    const auto* exports =
        reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(
            base + directory.VirtualAddress);
    const auto* names =
        reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const WORD*>(
        base + exports->AddressOfNameOrdinals);
    const auto* functions = reinterpret_cast<const DWORD*>(
        base + exports->AddressOfFunctions);
    for (DWORD index = 0; index < exports->NumberOfNames; ++index) {
        const auto* name = reinterpret_cast<const char*>(base + names[index]);
        if (aw::Crc32Str(name) == symbolHash) {
            target = const_cast<std::byte*>(
                base + functions[ordinals[index]]);
            break;
        }
    }
    return target;
}

void* LazyNtImport::Invoke() {
    return Resolve();
}

NTSTATUS AllocateVirtualMemory(HANDLE process, void** address,
                               std::size_t* size, ULONG allocationType,
                               ULONG protection) {
    SIZE_T requested = *size;
    const NTSTATUS status =
        NtAllocateVirtualMemory(process, address, 0, &requested,
                                allocationType, protection);
    *size = requested;
    return status;
}

NTSTATUS FreeVirtualMemory(HANDLE process, void** address,
                           std::size_t* size, ULONG freeType) {
    SIZE_T requested = *size;
    const NTSTATUS status =
        NtFreeVirtualMemory(process, address, &requested, freeType);
    *size = requested;
    return status;
}

NTSTATUS ProtectVirtualMemory(HANDLE process, void** address,
                              std::size_t* size, ULONG protection,
                              ULONG* oldProtection) {
    SIZE_T requested = *size;
    const NTSTATUS status =
        NtProtectVirtualMemory(process, address, &requested, protection,
                               oldProtection);
    *size = requested;
    return status;
}

NTSTATUS ReadVirtualMemory(HANDLE process, const void* address,
                           void* buffer, std::size_t size,
                           std::size_t* read) {
    SIZE_T count = 0;
    const NTSTATUS status =
        NtReadVirtualMemory(process, const_cast<void*>(address), buffer, size,
                            &count);
    if (read) {
        *read = count;
    }
    return status;
}

NTSTATUS WriteVirtualMemory(HANDLE process, void* address,
                            const void* buffer, std::size_t size,
                            std::size_t* written) {
    SIZE_T count = 0;
    const NTSTATUS status =
        NtWriteVirtualMemory(process, address, const_cast<void*>(buffer), size,
                             &count);
    if (written) {
        *written = count;
    }
    return status;
}

NTSTATUS OpenProcessWithAttributes(PHANDLE process, ACCESS_MASK access,
                                   POBJECT_ATTRIBUTES attributes,
                                   CLIENT_ID* clientId) {
    return NtOpenProcess(process, access, attributes, clientId);
}

NTSTATUS CreateRemoteThreadEx(HANDLE* thread, ACCESS_MASK access,
                              POBJECT_ATTRIBUTES attributes, HANDLE process,
                              PVOID startAddress, PVOID parameter,
                              ULONG flags, PSIZE_T zeroBits,
                              PVOID* win32StartAddress) {
    return NtCreateThreadEx(
        thread, access, attributes, process, startAddress, parameter, flags,
        zeroBits ? *zeroBits : 0, 0, 0, win32StartAddress);
}

NTSTATUS DeviceIoControl(HANDLE file, HANDLE event, PVOID apcContext,
                         PIO_STATUS_BLOCK status, ULONG code,
                         PVOID input, ULONG inputSize, PVOID output,
                         ULONG outputSize) {
    return STATUS_UNSUCCESSFUL; // NtDeviceIoControlFile(file, event, apcContext, status, code, input, inputSize, output, outputSize);
}

} // namespace devldr
