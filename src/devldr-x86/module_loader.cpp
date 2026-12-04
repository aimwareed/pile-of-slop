#include "module_loader.hpp"

#include "pe_image.hpp"

#include <winternl.h>

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "../aw-core-x86/string.hpp"
#include "../aw-ui-x86/concommand.hpp"
#include "../aw-ui-x86/context.hpp"

namespace devldr {
namespace {

struct SystemProcessInformation {
    ULONG nextEntryOffset;
    ULONG numberOfThreads;
    LARGE_INTEGER workingSetPrivateSize;
    ULONG hardFaultCount;
    ULONG numberOfThreadsHighWatermark;
    ULONGLONG cycleTime;
    LARGE_INTEGER createTime;
    LARGE_INTEGER userTime;
    LARGE_INTEGER kernelTime;
    UNICODE_STRING imageName;
    LONG basePriority;
    HANDLE uniqueProcessId;
    HANDLE inheritedFromUniqueProcessId;
};

struct WorkerState {
    ModuleLoader* owner;
    LoadRequest request;
};

using NtQuerySystemInformationFn = NTSTATUS(NTAPI*)(ULONG, PVOID, ULONG, PULONG);

constexpr NTSTATUS statusInfoLengthMismatch = static_cast<NTSTATUS>(0xC0000004L);

std::vector<SystemProcessInformation*> QueryProcesses(
    std::unique_ptr<std::byte[]>& storage) {
    static const auto query = reinterpret_cast<NtQuerySystemInformationFn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
    if (!query) {
        return {};
    }

    ULONG capacity = 4096;
    NTSTATUS status = statusInfoLengthMismatch;
    while (status == statusInfoLengthMismatch) {
        storage = std::make_unique<std::byte[]>(capacity);
        status = query(5 /* SystemProcessInformation */, storage.get(), capacity, nullptr);
        if (status == statusInfoLengthMismatch) {
            capacity *= 2;
        }
    }
    if (status < 0) {
        return {};
    }

    std::vector<SystemProcessInformation*> processes;
    auto* current = reinterpret_cast<SystemProcessInformation*>(storage.get());
    while (current) {
        processes.push_back(current);
        if (current->nextEntryOffset == 0) {
            break;
        }
        current = reinterpret_cast<SystemProcessInformation*>(
            reinterpret_cast<std::byte*>(current) + current->nextEntryOffset);
    }
    return processes;
}

bool ResolveProcess(const LoadRequest& request, DWORD& processId) {
    if (request.processId != 0) {
        processId = request.processId;
        return true;
    }

    std::unique_ptr<std::byte[]> storage;
    for (const auto* process : QueryProcesses(storage)) {
        if (!process->imageName.Buffer) {
            continue;
        }
        const std::string image = aw::UTF16ToUTF8(&process->imageName);
        if (_stricmp(image.c_str(), aw::UTF16ToUTF8(request.processName).c_str()) == 0) {
            processId = static_cast<DWORD>(
                reinterpret_cast<std::uintptr_t>(process->uniqueProcessId));
            return true;
        }
    }
    return false;
}

bool WriteRemote(HANDLE process, std::uintptr_t address, const void* data,
                 std::size_t size) {
    SIZE_T written = 0;
    return WriteProcessMemory(process, reinterpret_cast<void*>(address), data, size,
                              &written) &&
           written == size;
}

bool ApplyRelocations(const PEImage& image, std::uint32_t remoteBase) {
    const auto& bytes = image.ImageBytes();
    if (bytes.size() < sizeof(IMAGE_DOS_HEADER)) {
        return false;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
    if (dos->e_lfanew <= 0 ||
        static_cast<std::size_t>(dos->e_lfanew) > bytes.size() - sizeof(DWORD)) {
        return false;
    }
    const auto* nt =
        reinterpret_cast<const IMAGE_NT_HEADERS32*>(bytes.data() + dos->e_lfanew);
    const WORD magic = nt->OptionalHeader.Magic;
    const bool pe32 = magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC;
    if (!pe32 && magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) {
        return false;
    }

    const DWORD relocationRva =
        pe32 ? nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].VirtualAddress
             : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                   ->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC]
                   .VirtualAddress;
    const DWORD relocationSize =
        pe32 ? nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC].Size
             : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                   ->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC]
                   .Size;
    if (!relocationRva || !relocationSize) {
        return true;
    }
    if (relocationRva >= bytes.size() || relocationSize > bytes.size() - relocationRva) {
        return false;
    }

    const std::int64_t delta =
        static_cast<std::int64_t>(remoteBase) - static_cast<std::int64_t>(image.ImageBase());
    std::size_t offset = relocationRva;
    while (offset + sizeof(IMAGE_BASE_RELOCATION) <= relocationRva + relocationSize) {
        const auto* block =
            reinterpret_cast<const IMAGE_BASE_RELOCATION*>(bytes.data() + offset);
        if (block->SizeOfBlock < sizeof(*block) ||
            block->SizeOfBlock > relocationRva + relocationSize - offset) {
            return false;
        }
        const std::size_t count =
            (block->SizeOfBlock - sizeof(*block)) / sizeof(WORD);
        const auto* entries = reinterpret_cast<const WORD*>(block + 1);
        for (std::size_t index = 0; index < count; ++index) {
            const WORD type = entries[index] >> 12;
            const WORD shift = entries[index] & 0x0fff;
            const std::size_t target = block->VirtualAddress + shift;
            if (type == IMAGE_REL_BASED_ABSOLUTE) {
                continue;
            }
            if (type == IMAGE_REL_BASED_HIGHLOW && target + sizeof(DWORD) <= bytes.size()) {
                auto value = *reinterpret_cast<const DWORD*>(bytes.data() + target);
                value += static_cast<DWORD>(delta);
                std::memcpy(const_cast<std::byte*>(bytes.data() + target), &value, sizeof(value));
            } else if (type == IMAGE_REL_BASED_DIR64 && target + sizeof(ULONGLONG) <= bytes.size()) {
                auto value = *reinterpret_cast<const ULONGLONG*>(bytes.data() + target);
                value += static_cast<ULONGLONG>(delta);
                std::memcpy(const_cast<std::byte*>(bytes.data() + target), &value, sizeof(value));
            } else if (type == IMAGE_REL_BASED_HIGH &&
                       target + sizeof(WORD) <= bytes.size()) {
                auto value = *reinterpret_cast<const WORD*>(bytes.data() + target);
                value += static_cast<WORD>((delta >> 16) & 0xffff);
                std::memcpy(const_cast<std::byte*>(bytes.data() + target), &value, sizeof(value));
            } else if (type == IMAGE_REL_BASED_LOW &&
                       target + sizeof(WORD) <= bytes.size()) {
                auto value = *reinterpret_cast<const WORD*>(bytes.data() + target);
                value += static_cast<WORD>(delta & 0xffff);
                std::memcpy(const_cast<std::byte*>(bytes.data() + target), &value, sizeof(value));
            }
        }
        offset += block->SizeOfBlock;
    }
    return true;
}

bool ResolveImports(PEImage& image) {
    const auto& bytes = image.ImageBytes();
    if (bytes.size() < sizeof(IMAGE_DOS_HEADER)) {
        return false;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
    const auto* nt =
        reinterpret_cast<const IMAGE_NT_HEADERS32*>(bytes.data() + dos->e_lfanew);
    const bool pe32 = nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC;
    const DWORD importRva =
        pe32 ? nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress
             : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                   ->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT]
                   .VirtualAddress;
    if (!importRva) {
        return true;
    }

    auto& mutableBytes = image.ImageBytes();
    auto* descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
        mutableBytes.data() + importRva);
    for (; descriptor->Name; ++descriptor) {
        const auto* moduleName =
            reinterpret_cast<const char*>(mutableBytes.data() + descriptor->Name);
        HMODULE library = LoadLibraryA(moduleName);
        if (!library) {
            return false;
        }

        const std::size_t thunkSize = pe32 ? sizeof(IMAGE_THUNK_DATA32)
                                           : sizeof(IMAGE_THUNK_DATA64);
        auto* originalThunks =
            reinterpret_cast<IMAGE_THUNK_DATA32*>(mutableBytes.data() +
                                                  (descriptor->OriginalFirstThunk
                                                       ? descriptor->OriginalFirstThunk
                                                       : descriptor->FirstThunk));
        auto* firstThunks =
            reinterpret_cast<IMAGE_THUNK_DATA32*>(mutableBytes.data() +
                                                  descriptor->FirstThunk);
        for (std::size_t index = 0;; ++index) {
            const auto original = *reinterpret_cast<const std::uint64_t*>(
                reinterpret_cast<const std::byte*>(originalThunks) + index * thunkSize);
            if (original == 0) {
                break;
            }
            FARPROC address = nullptr;
            const std::uint64_t ordinalMask = pe32 ? 0x80000000ull : 0x8000000000000000ull;
            if ((original & ordinalMask) != 0) {
                address = GetProcAddress(library, reinterpret_cast<const char*>(
                    static_cast<std::uintptr_t>(original & 0xffff)));
            } else {
                const auto* import = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(
                    mutableBytes.data() + original);
                address = GetProcAddress(library, import->Name);
            }
            if (!address) {
                return false;
            }
            if (pe32) {
                firstThunks[index].u1.Function =
                    static_cast<DWORD>(reinterpret_cast<std::uintptr_t>(address));
            } else {
                reinterpret_cast<IMAGE_THUNK_DATA64*>(firstThunks)[index].u1.Function =
                    reinterpret_cast<ULONGLONG>(address);
            }
        }
    }
    return true;
}

bool ManualMap(HANDLE process, PEImage& image, InjectionMethod method) {
    const auto& bytes = image.ImageBytes();
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
    const auto* nt =
        reinterpret_cast<const IMAGE_NT_HEADERS32*>(bytes.data() + dos->e_lfanew);
    const DWORD sizeOfImage = nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC
                                  ? nt->OptionalHeader.SizeOfImage
                                  : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                                        ->OptionalHeader.SizeOfImage;

    void* remoteImage = VirtualAllocEx(process, nullptr, sizeOfImage,
                                      MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remoteImage) {
        return false;
    }
    const auto remoteBase = static_cast<std::uint32_t>(
        reinterpret_cast<std::uintptr_t>(remoteImage));
    if (!ApplyRelocations(image, remoteBase) || !ResolveImports(image) ||
        !WriteRemote(process, remoteBase, image.ImageBytes().data(), sizeOfImage)) {
        VirtualFreeEx(process, remoteImage, 0, MEM_RELEASE);
        return false;
    }

    if (method == InjectionMethod::MapOnly || image.EntryPoint() == 0) {
        return true;
    }
    const auto remoteEntry = reinterpret_cast<LPTHREAD_START_ROUTINE>(
        reinterpret_cast<std::uintptr_t>(remoteImage) + image.EntryPoint());
    const HANDLE thread = CreateRemoteThread(process, nullptr, 0, remoteEntry,
                                             remoteImage, 0, nullptr);
    if (!thread) {
        VirtualFreeEx(process, remoteImage, 0, MEM_RELEASE);
        return false;
    }
    WaitForSingleObject(thread, 30000);
    CloseHandle(thread);
    return true;
}

bool DebugProcess(LoadRequest& request, DWORD processId, HANDLE process) {
    if (!DebugActiveProcess(processId)) {
        return false;
    }
    DebugSetProcessKillOnExit(FALSE);

    DEBUG_EVENT event{};
    bool running = true;
    while (running) {
        if (!WaitForDebugEvent(&event, 1000)) {
            continue;
        }
        DWORD continueStatus = DBG_EXCEPTION_NOT_HANDLED;
        switch (event.dwDebugEventCode) {
        case EXIT_PROCESS_DEBUG_EVENT:
            running = false;
            continueStatus = DBG_CONTINUE;
            break;
        case CREATE_PROCESS_DEBUG_EVENT:
            if (event.u.CreateProcessInfo.hFile) {
                CloseHandle(event.u.CreateProcessInfo.hFile);
            }
            continueStatus = DBG_CONTINUE;
            break;
        case LOAD_DLL_DEBUG_EVENT:
            if (event.u.LoadDll.hFile) {
                CloseHandle(event.u.LoadDll.hFile);
            }
            continueStatus = DBG_CONTINUE;
            break;
        case EXCEPTION_DEBUG_EVENT:
            continueStatus = event.u.Exception.ExceptionRecord.ExceptionCode ==
                                     EXCEPTION_BREAKPOINT
                                 ? DBG_CONTINUE
                                 : DBG_EXCEPTION_NOT_HANDLED;
            break;
        default:
            continueStatus = DBG_CONTINUE;
            break;
        }
        ContinueDebugEvent(event.dwProcessId, event.dwThreadId, continueStatus);
    }
    DebugActiveProcessStop(processId);
    return request.exitAfterLoad;
}

} // namespace

ModuleLoader::~ModuleLoader() {
    std::lock_guard lock(mutex);
    if (worker) {
        WaitForSingleObject(worker, 30000);
        CloseHandle(worker);
        worker = nullptr;
    }
}

bool ModuleLoader::Busy() {
    std::lock_guard lock(mutex);
    if (!worker) {
        return false;
    }
    if (WaitForSingleObject(worker, 0) == WAIT_TIMEOUT) {
        return true;
    }
    CloseHandle(worker);
    worker = nullptr;
    return false;
}

void ModuleLoader::Submit(const std::vector<std::string>& arguments) {
    if (arguments.size() < 3 || Busy()) {
        return;
    }

    auto state = std::make_unique<WorkerState>();
    state->owner = this;
    state->request.processName = aw::UTF8ToUTF16(arguments[1]);
    state->request.moduleName = aw::UTF8ToUTF16(arguments[2]);
    if (arguments.size() > 3) {
        int method = 0;
        const auto& text = arguments[3];
        std::from_chars(text.data(), text.data() + text.size(), method);
        state->request.method = static_cast<InjectionMethod>(method);
    }
    state->request.debugMode = arguments.size() > 4 && arguments[4] != "0";
    state->request.exitAfterLoad = arguments.size() > 5 && arguments[5] != "0";
    state->request.mapSyscalls = arguments.size() > 6 && arguments[6] != "0";

    std::lock_guard lock(mutex);
    worker = CreateThread(nullptr, 0, &ModuleLoader::ThreadEntry, state.get(), 0, nullptr);
    if (worker) {
        state.release();
    }
}

DWORD WINAPI ModuleLoader::ThreadEntry(void* parameter) {
    std::unique_ptr<WorkerState> state(static_cast<WorkerState*>(parameter));
    Run(state->request);
    return 0;
}

bool ModuleLoader::Run(LoadRequest& request) {
    DWORD processId = 0;
    if (!ResolveProcess(request, processId)) {
        return false;
    }

    const HANDLE process =
        OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                        PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ,
                    FALSE, processId);
    if (!process) {
        return false;
    }

    if (request.debugMode) {
        DebugProcess(request, processId, process);
    }

    const std::uintptr_t moduleSize = static_cast<std::uintptr_t>(GetFileAttributesW(
        request.moduleName.c_str()));
    if (moduleSize == INVALID_FILE_ATTRIBUTES) {
        CloseHandle(process);
        return false;
    }

    PEImage image = PEImage::Load(request.moduleName, PEFormat::PE32);
    if (!image) {
        image = PEImage::Load(request.moduleName, PEFormat::PE32Plus);
    }
    const bool mapped = image && ManualMap(process, image, request.method);
    if (mapped && request.exitAfterLoad) {
        TerminateProcess(process, 0);
    }
    CloseHandle(process);
    return mapped;
}

void RegisterLoadModuleCommand(aw::ui::CommandContext& commands, ModuleLoader& loader) {
    auto* command = commands.RegisterCommand(
        "loadmodule",
        [](void* argument, std::vector<std::string>& args) {
            static_cast<ModuleLoader*>(argument)->Submit(args);
        },
        &loader);
    command->SetDescription("Load DLL into process.");
    command->SetUsage("<process> <module> <method> <exitload> <mapsyscall>");
}

} // namespace devldr
