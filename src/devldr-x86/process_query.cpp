#include "process_query.hpp"

#include <algorithm>
#include <array>
#include <cwctype>
#include <iterator>
#include <limits>
#include <utility>

#include "../aw-core-x86/crc32.hpp"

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
// __declspec(dllimport) NTSTATUS NTAPI NtQueryInformationThread(
//     HANDLE, THREADINFOCLASS, PVOID, ULONG, PULONG);
// __declspec(dllimport) NTSTATUS NTAPI NtQueryInformationProcess(
//     HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);
}

namespace devldr {
namespace {

using NtQuerySystemInformationFn =
    NTSTATUS(NTAPI*)(SYSTEM_INFORMATION_CLASS, PVOID, ULONG, PULONG);

constexpr SYSTEM_INFORMATION_CLASS systemProcessInformation =
    static_cast<SYSTEM_INFORMATION_CLASS>(5);
constexpr NTSTATUS statusInfoLengthMismatch =
    static_cast<NTSTATUS>(0xC0000004L);
constexpr NTSTATUS statusProcedureNotFound =
    static_cast<NTSTATUS>(0xC000007AL);
constexpr DWORD currentProcessId = static_cast<DWORD>(-1);

struct ThreadBasicInformationData {
    NTSTATUS exitStatus;
    PVOID tebBaseAddress;
    CLIENT_ID clientId;
    ULONG_PTR affinityMask;
    LONG priority;
    LONG basePriority;
};

struct WindowSearchState {
    const WindowSearch* search;
    HWND result;
};

BOOL WINAPI FindProcessWindowCallback(HWND window, LPARAM parameter) {
    auto& state = *reinterpret_cast<WindowSearchState*>(parameter);
    DWORD processId = 0;
    if (!GetWindowThreadProcessId(window, &processId) ||
        processId != state.search->processId) {
        return TRUE;
    }

    wchar_t text[1024]{};
    if (!state.search->className.empty()) {
        GetClassNameW(window, text, static_cast<int>(std::size(text)));
        if (state.search->className != text) {
            return TRUE;
        }
    }
    if (!state.search->title.empty()) {
        GetWindowTextW(window, text, static_cast<int>(std::size(text)));
        if (state.search->title != text) {
            return TRUE;
        }
    }
    state.result = window;
    return FALSE;
}

NtQuerySystemInformationFn ResolveSystemInformation() {
    static const auto query = reinterpret_cast<NtQuerySystemInformationFn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"),
                       "NtQuerySystemInformation"));
    return query;
}

std::wstring Lowercase(std::wstring value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](wchar_t ch) { return static_cast<wchar_t>(std::towlower(ch)); });
    return value;
}

} // namespace

// 0x4040B0 and 0x467DB0 allocate a growing buffer and repeat
// NtQuerySystemInformation(SystemProcessInformation) on STATUS_INFO_LENGTH_MISMATCH.
ProcessSnapshot::ProcessSnapshot() {
    const auto query = ResolveSystemInformation();
    if (!query) {
        status = statusProcedureNotFound;
        return;
    }

    ULONG capacity = 0x1000;
    do {
        storage.assign(capacity, std::byte{});
        status = query(systemProcessInformation, storage.data(), capacity, nullptr);
        if (status == statusInfoLengthMismatch) {
            if (capacity > std::numeric_limits<ULONG>::max() / 2) {
                status = STATUS_NO_MEMORY;
                return;
            }
            capacity *= 2;
        }
    } while (status == statusInfoLengthMismatch);

    if (status < 0) {
        return;
    }

    auto* current =
        reinterpret_cast<const SystemProcessInformation*>(storage.data());
    while (current) {
        const DWORD id = static_cast<DWORD>(
            reinterpret_cast<std::uintptr_t>(current->UniqueProcessId));
        const DWORD parentId = static_cast<DWORD>(
            reinterpret_cast<std::uintptr_t>(current->InheritedFromUniqueProcessId));
        std::wstring image;
        if (current->ImageName.Buffer && current->ImageName.Length) {
            image.assign(current->ImageName.Buffer,
                         current->ImageName.Length / sizeof(wchar_t));
        }
        entries.push_back(Entry{
            id,
            parentId,
            static_cast<ULONGLONG>(current->CreateTime.QuadPart),
            image,
        });
        if (!image.empty()) {
            names.push_back(std::move(image));
        }

        if (current->NextEntryOffset == 0) {
            break;
        }
        current = reinterpret_cast<const SystemProcessInformation*>(
            reinterpret_cast<const std::byte*>(current) +
            current->NextEntryOffset);
    }

    std::sort(names.begin(), names.end(), [](const std::wstring& left,
                                             const std::wstring& right) {
        return Lowercase(left) < Lowercase(right);
    });
    auto equalNoCase = [](const std::wstring& left, const std::wstring& right) {
        return Lowercase(left) == Lowercase(right);
    };
    names.erase(std::unique(names.begin(), names.end(), equalNoCase), names.end());
}

std::optional<DWORD> ProcessSnapshot::FindId(
    std::wstring_view name, bool includeCurrentProcess) const {
    const std::wstring wanted = Lowercase(std::wstring(name));
    for (const auto& entry : entries) {
        if (!includeCurrentProcess && entry.id == currentProcessId) {
            continue;
        }
        if (Lowercase(entry.name) == wanted) {
            return entry.id;
        }
    }
    return std::nullopt;
}

std::optional<DWORD> ProcessSnapshot::ParentOf(DWORD processId) const {
    const auto found = std::find_if(entries.begin(), entries.end(),
                                    [processId](const Entry& entry) {
                                        return entry.id == processId;
                                    });
    return found == entries.end() ? std::nullopt
                                  : std::optional<DWORD>(found->parentId);
}

std::optional<DWORD> ProcessSnapshot::NewestParentOf(DWORD processId) const {
    const auto child = std::find_if(entries.begin(), entries.end(),
                                    [processId](const Entry& entry) {
                                        return entry.id == processId;
                                    });
    if (child == entries.end()) {
        return std::nullopt;
    }

    const Entry* newest = nullptr;
    for (const auto& entry : entries) {
        if (entry.id != child->parentId || entry.id == currentProcessId) {
            continue;
        }
        if (!newest || entry.createTime > newest->createTime) {
            newest = &entry;
        }
    }
    return newest ? std::optional<DWORD>(newest->id) : std::nullopt;
}

// 0x467910 enumerates top-level windows for the target process and applies
// optional exact class-name and title filters.
HWND FindProcessWindow(const WindowSearch& search) {
    WindowSearchState state{&search, nullptr};
    EnumWindows(FindProcessWindowCallback,
                reinterpret_cast<LPARAM>(&state));
    return state.result;
}

bool PrimeRemoteThreadContext(DWORD processId, DWORD threadId) {
    const HANDLE process = OpenProcess(PROCESS_VM_READ, FALSE, processId);
    const HANDLE thread =
        OpenThread(THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE,
                   threadId);
    if (!process || !thread) {
        if (process) {
            CloseHandle(process);
        }
        if (thread) {
            CloseHandle(thread);
        }
        return false;
    }

    CONTEXT context{};
    context.ContextFlags =
        CONTEXT_CONTROL | CONTEXT_INTEGER | CONTEXT_SEGMENTS;
    const bool gathered = GetThreadContext(thread, &context) != FALSE;
    context.ContextFlags &= gathered ? static_cast<DWORD>(-1) : 0;

    ThreadBasicInformationData information{};
    ULONG returned = 0;
    std::array<std::byte, 0xFBC> stack{};
    SIZE_T read = 0;
    if (NtQueryInformationThread(thread, /* ThreadBasicInformation */ THREADINFOCLASS(0), &information,
                                 sizeof(information), &returned) >= 0) {
        ReadProcessMemory(process,
                          information.tebBaseAddress, stack.data(),
                          stack.size(), &read);
    }

    CloseHandle(thread);
    CloseHandle(process);
    return gathered;
}

RemoteProcess::RemoteProcess(DWORD id, ACCESS_MASK access)
    : processId(id) {
    OBJECT_ATTRIBUTES attributes{};
    attributes.Length = sizeof(attributes);
    CLIENT_ID clientId{};
    clientId.UniqueProcess = reinterpret_cast<HANDLE>(
        static_cast<std::uintptr_t>(processId));
    status = NtOpenProcess(&handle, access, &attributes, &clientId);
    if (status < 0) {
        handle = nullptr;
    }
}

RemoteProcess::~RemoteProcess() {
    if (handle) {
        NtClose(handle);
    }
}

RemoteProcess::RemoteProcess(RemoteProcess&& other) noexcept
    : handle(std::exchange(other.handle, nullptr)),
      processId(std::exchange(other.processId, 0)),
      status(std::exchange(other.status, STATUS_UNSUCCESSFUL)) {}

RemoteProcess& RemoteProcess::operator=(RemoteProcess&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    if (handle) {
        NtClose(handle);
    }
    handle = std::exchange(other.handle, nullptr);
    processId = std::exchange(other.processId, 0);
    status = std::exchange(other.status, STATUS_UNSUCCESSFUL);
    return *this;
}

// 0x404170/0x4045F0 search upward from the preferred base for a free
// allocation; 0x404270/0x404900 release or execute against remote memory.
void* RemoteProcess::Allocate(std::size_t size, ULONG protection,
                              std::uintptr_t preferred) const {
    void* address = reinterpret_cast<void*>(preferred);
    SIZE_T requested = size;
    const NTSTATUS result =
        NtAllocateVirtualMemory(handle, &address, 0, &requested,
                                MEM_COMMIT | MEM_RESERVE, protection);
    return result >= 0 ? address : nullptr;
}

void* RemoteProcess::AllocateInRange(std::size_t size, ULONG protection,
                                     std::uintptr_t low,
                                     std::uintptr_t high) const {
    for (std::uintptr_t address = (low + 0xffff) & ~std::uintptr_t{0xffff};
         address < high; address += 0x10000) {
        void* candidate = reinterpret_cast<void*>(address);
        SIZE_T requested = size;
        if (NtAllocateVirtualMemory(handle, &candidate, 0, &requested,
                                    MEM_COMMIT | MEM_RESERVE,
                                    protection) >= 0) {
            return candidate;
        }
    }
    return nullptr;
}

bool RemoteProcess::Free(void* address) const {
    SIZE_T size = 0;
    return NtFreeVirtualMemory(handle, &address, &size, MEM_RELEASE) >= 0;
}

bool RemoteProcess::Protect(void* address, std::size_t size, ULONG protection,
                            ULONG* oldProtection) const {
    void* base = address;
    SIZE_T length = size;
    ULONG previous = 0;
    const bool ok =
        NtProtectVirtualMemory(handle, &base, &length, protection,
                               &previous) >= 0;
    if (oldProtection) {
        *oldProtection = previous;
    }
    return ok;
}

// 0x4044F0 and the driver fallback at 0x404F50.
bool RemoteProcess::Read(void* destination, std::uintptr_t source,
                         std::size_t size) const {
    SIZE_T read = 0;
    return NtReadVirtualMemory(handle, reinterpret_cast<void*>(source),
                               destination, size, &read) >= 0 &&
           read == size;
}

// 0x404570 and the driver fallback at 0x404FD0.
bool RemoteProcess::Write(std::uintptr_t destination, const void* source,
                          std::size_t size) const {
    SIZE_T written = 0;
    return NtWriteVirtualMemory(handle,
                                reinterpret_cast<void*>(destination),
                                const_cast<void*>(source), size,
                                &written) >= 0 &&
           written == size;
}

// 0x404300/0x404A10 walk the remote PEB loader list and match the lower-case
// BaseDllName hash.
std::optional<std::wstring> RemoteProcess::FindModulePath(
    std::uint32_t nameHash) const {
    PROCESS_BASIC_INFORMATION basic{};
    ULONG returned = 0;
    if (NtQueryInformationProcess(handle, ProcessBasicInformation, &basic,
                                  sizeof(basic), &returned) < 0) {
        return std::nullopt;
    }

    struct Peb32 {
        std::byte reserved[0x0c];
        std::uint32_t ldr;
    } peb{};
    if (!Read(&peb, reinterpret_cast<std::uintptr_t>(basic.PebBaseAddress),
              sizeof(peb)) ||
        !peb.ldr) {
        return std::nullopt;
    }

    struct LdrData32 {
        std::uint32_t length;
        std::uint32_t initialized;
        std::uint32_t ssHandle;
        std::uint32_t inLoadOrder[2];
        std::uint32_t inMemoryOrder[2];
        std::uint32_t inInitializationOrder[2];
    } ldr{};
    if (!Read(&ldr, peb.ldr, sizeof(ldr))) {
        return std::nullopt;
    }

    const std::uint32_t head =
        peb.ldr + offsetof(LdrData32, inLoadOrder);
    std::uint32_t current = ldr.inLoadOrder[0];
    for (std::size_t guard = 0; guard < 4096 && current && current != head;
         ++guard) {
        struct Entry32 {
            std::uint32_t inLoadOrder[2];
            std::uint32_t inMemoryOrder[2];
            std::uint32_t inInitializationOrder[2];
            std::uint32_t dllBase;
            std::uint32_t entryPoint;
            std::uint32_t sizeOfImage;
            UNICODE_STRING fullDllName;
            UNICODE_STRING baseDllName;
        } entry{};
        const std::uintptr_t entryAddress =
            current - offsetof(Entry32, inLoadOrder);
        if (!Read(&entry, entryAddress, sizeof(entry))) {
            return std::nullopt;
        }
        if (entry.baseDllName.Buffer && entry.baseDllName.Length) {
            std::wstring name(entry.baseDllName.Length / sizeof(wchar_t),
                              L'\0');
            if (Read(name.data(),
                     reinterpret_cast<std::uintptr_t>(entry.baseDllName.Buffer),
                     entry.baseDllName.Length) &&
                aw::Crc32StrWideLower(
                    name.c_str(),
                    static_cast<unsigned int>(name.size())) == nameHash) {
                return name;
            }
        }
        current = entry.inLoadOrder[0];
    }
    return std::nullopt;
}

} // namespace devldr
