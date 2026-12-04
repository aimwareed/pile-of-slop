#pragma once

#include <windows.h>
#include <winternl.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#define STATUS_UNSUCCESSFUL ((NTSTATUS)0xC0000001L)

namespace devldr {

// Shape returned by SystemProcessInformation. The trailing fields vary with
// the host Windows version, so traversal must always use NextEntryOffset.
struct SystemProcessInformation {
    ULONG NextEntryOffset;
    ULONG NumberOfThreads;
    LARGE_INTEGER WorkingSetPrivateSize;
    ULONG HardFaultCount;
    ULONG NumberOfThreadsHighWatermark;
    ULONGLONG CycleTime;
    LARGE_INTEGER CreateTime;
    LARGE_INTEGER UserTime;
    LARGE_INTEGER KernelTime;
    UNICODE_STRING ImageName;
    LONG BasePriority;
    HANDLE UniqueProcessId;
    HANDLE InheritedFromUniqueProcessId;
};

class ProcessSnapshot {
public:
    ProcessSnapshot();

    explicit operator bool() const { return status >= 0; }
    NTSTATUS Status() const { return status; }
    const std::vector<std::wstring>& Names() const { return names; }

    std::optional<DWORD> FindId(std::wstring_view name,
                                bool includeCurrentProcess = false) const;
    std::optional<DWORD> ParentOf(DWORD processId) const;
    std::optional<DWORD> NewestParentOf(DWORD processId) const;

private:
    struct Entry {
        DWORD id;
        DWORD parentId;
        ULONGLONG createTime;
        std::wstring name;
    };

    std::vector<std::byte> storage;
    std::vector<Entry> entries;
    std::vector<std::wstring> names;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
};

struct WindowSearch {
    DWORD processId;
    std::wstring_view className;
    std::wstring_view title;
};

HWND FindProcessWindow(const WindowSearch& search);

// 0x40F3D0. Opens the target process/thread, queries the thread's basic
// information and primes the x86 CONTEXT with the remote stack bytes. This is
// the hook-context preparation path used before the loader writes its trampoline.
bool PrimeRemoteThreadContext(DWORD processId, DWORD threadId);

class RemoteProcess {
public:
    RemoteProcess() = default;
    explicit RemoteProcess(DWORD processId, ACCESS_MASK access);
    ~RemoteProcess();
    RemoteProcess(const RemoteProcess&) = delete;
    RemoteProcess& operator=(const RemoteProcess&) = delete;
    RemoteProcess(RemoteProcess&& other) noexcept;
    RemoteProcess& operator=(RemoteProcess&& other) noexcept;

    explicit operator bool() const { return handle != nullptr; }
    HANDLE Handle() const { return handle; }
    DWORD Id() const { return processId; }
    NTSTATUS Status() const { return status; }

    void* Allocate(std::size_t size, ULONG protection = PAGE_READWRITE,
                   std::uintptr_t preferred = 0) const;
    void* AllocateInRange(std::size_t size, ULONG protection,
                          std::uintptr_t low = 0x10000,
                          std::uintptr_t high = 0x7fff0000) const;
    bool Free(void* address) const;
    bool Protect(void* address, std::size_t size, ULONG protection,
                 ULONG* oldProtection = nullptr) const;
    bool Read(void* destination, std::uintptr_t source, std::size_t size) const;
    bool Write(std::uintptr_t destination, const void* source,
               std::size_t size) const;
    std::optional<std::wstring> FindModulePath(std::uint32_t nameHash) const;

private:
    HANDLE handle = nullptr;
    DWORD processId = 0;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
};

} // namespace devldr
