#include "processmodule.hpp"
#include "crc32.hpp"
#include "errorhandler.hpp"
#include "ldrentry.hpp"
#include "rawhasher.hpp"

#include <unordered_map>

namespace aw {

namespace {

struct PebLdrDataFull {
    ULONG Length;
    BOOLEAN Initialized;
    PVOID SsHandle;
    LIST_ENTRY InLoadOrderModuleList;
};

struct PebMinimal {
    BYTE Reserved1[12];
    PebLdrDataFull* Ldr;
    BYTE Reserved2[144];
    CRITICAL_SECTION* LoaderLock;
};

inline PebMinimal* GetCurrentPeb() {
    return reinterpret_cast<PebMinimal*>(NtCurrentTeb()->ProcessEnvironmentBlock);
}

} // namespace

ProcessModuleInfo& GetCachedModuleInfo(unsigned int nameHash) {
    static std::unordered_map<unsigned int, ProcessModuleInfo, RawHasher<unsigned int>> cachedModules;
    auto it = cachedModules.find(nameHash);
    if (it != cachedModules.end()) {
        return it->second;
    }
    auto& info = cachedModules[nameHash];
    info.Init(nameHash, true, true);
    return info;
}

bool ProcessModuleInfo::Init(unsigned int nameHash, bool wait, bool required) {
    base = GetModuleBase(nameHash, wait, required);
    if (!base) {
        return false;
    }
    size = GetModuleSize(base);
    InitSections(base, required);
    return true;
}

bool ProcessModuleInfo::InitFromBase(unsigned int moduleBase, bool required) {
    base = moduleBase;
    if (!moduleBase) {
        return false;
    }
    size = GetModuleSize(moduleBase);
    InitSections(moduleBase, required);
    return true;
}

bool ProcessModuleInfo::IsAddressValid(unsigned int addr) const {
    return addr >= base && addr < (base + size);
}

unsigned int GetModuleSize(unsigned int base) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(static_cast<uintptr_t>(base));
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(static_cast<uintptr_t>(base) + dos->e_lfanew);
    return nt->OptionalHeader.SizeOfImage;
}

bool GetModuleSection(unsigned int base, unsigned int nameHash, unsigned int* outStart, unsigned int* outSize, bool required) {
    if (!base) {
        if (required) ErrorHandler("Generic");
        return false;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(static_cast<uintptr_t>(base));
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(static_cast<uintptr_t>(base) + dos->e_lfanew);
    const auto* sec = IMAGE_FIRST_SECTION(nt);
    for (WORD i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
        if (Crc32Str(reinterpret_cast<const char*>(sec->Name), 8) == nameHash) {
            *outStart = base + sec->VirtualAddress;
            *outSize = sec->Misc.VirtualSize;
            return true;
        }
    }
    if (required) {
        ErrorHandler("Generic");
    }
    return false;
}

bool ProcessModuleInfo::InitSections(unsigned int moduleBase, bool required) {
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(static_cast<uintptr_t>(moduleBase));
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(static_cast<uintptr_t>(moduleBase) + dos->e_lfanew);

    if (!GetModuleSection(moduleBase, 0xA21C1EA3u, &textStart, &textSize, required)) { // ".text"
        textStart = moduleBase + nt->OptionalHeader.BaseOfCode;
        textSize = nt->OptionalHeader.SizeOfCode;
    }
    if (!GetModuleSection(moduleBase, 0x83C15A35u, &rdataStart, &rdataSize, required)) { // ".rdata"
        rdataStart = moduleBase + nt->OptionalHeader.BaseOfCode + nt->OptionalHeader.SizeOfCode;
        rdataSize = nt->OptionalHeader.SizeOfInitializedData + nt->OptionalHeader.SizeOfUninitializedData;
    }
    if (!GetModuleSection(moduleBase, 0x34644A07u, &dataStart, &dataSize, required)) { // ".data"
        dataStart = moduleBase + nt->OptionalHeader.BaseOfCode + nt->OptionalHeader.SizeOfCode;
        dataSize = nt->OptionalHeader.SizeOfInitializedData + nt->OptionalHeader.SizeOfUninitializedData;
    }
    return textSize && rdataSize && dataSize;
}

unsigned int GetModuleExport(unsigned int base, unsigned int nameHash, bool required) {
    if (!base) {
        if (required) ErrorHandler("Generic");
        return 0;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(static_cast<uintptr_t>(base));
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(static_cast<uintptr_t>(base) + dos->e_lfanew);
    const auto& expDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    const auto* exp = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(static_cast<uintptr_t>(base) + expDir.VirtualAddress);

    const auto* funcs = reinterpret_cast<const DWORD*>(static_cast<uintptr_t>(base) + exp->AddressOfFunctions);
    const auto* names = reinterpret_cast<const DWORD*>(static_cast<uintptr_t>(base) + exp->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const WORD*>(static_cast<uintptr_t>(base) + exp->AddressOfNameOrdinals);

    for (DWORD i = 0; i < exp->NumberOfNames; ++i) {
        const char* fnName = reinterpret_cast<const char*>(static_cast<uintptr_t>(base) + names[i]);
        if (Crc32Str(fnName) == nameHash) {
            return base + funcs[ordinals[i]];
        }
    }
    if (required) {
        ErrorHandler("Generic");
    }
    return 0;
}

void EnumPebModuleEntries(bool (*callback)(_LDR_DATA_TABLE_ENTRY*, void*), void* userData) {
    PebMinimal* peb = GetCurrentPeb();
    EnterCriticalSection(peb->LoaderLock);
    LIST_ENTRY* head = &peb->Ldr->InLoadOrderModuleList;
    for (LIST_ENTRY* cur = head->Flink; cur != head; cur = cur->Flink) {
        if (!callback(reinterpret_cast<_LDR_DATA_TABLE_ENTRY*>(cur), userData)) {
            break;
        }
    }
    LeaveCriticalSection(peb->LoaderLock);
}

unsigned int GetModuleBase(unsigned int nameHash, bool wait, bool required) {
    PebMinimal* peb = GetCurrentPeb();
    for (;;) {
        unsigned int found = 0;
        EnterCriticalSection(peb->LoaderLock);
        LIST_ENTRY* head = &peb->Ldr->InLoadOrderModuleList;
        for (LIST_ENTRY* cur = head->Flink; cur != head; cur = cur->Flink) {
            const auto* entry = reinterpret_cast<const LdrEntryFull*>(cur);
            if (!entry->BaseDllName.Buffer) {
                continue;
            }
            if (nameHash == 0 || Crc32StrLower(&entry->BaseDllName) == nameHash) {
                found = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(entry->DllBase));
                break;
            }
        }
        LeaveCriticalSection(peb->LoaderLock);

        if (found) {
            return found;
        }
        if (!wait) {
            if (required) {
                ErrorHandler("Generic");
            }
            return 0;
        }
        Sleep(100);
    }
}

} // namespace aw
