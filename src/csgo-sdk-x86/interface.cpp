#include "interface.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-core-x86/rawhasher.hpp"
#include "../aw-core-x86/x86rel.hpp"
#include <cstdlib>
#include <cstring>
#include <unordered_map>

namespace aw::csgo::sdk {
unsigned int GetCachedCreateInterfaceFn(unsigned int module) {
    static std::unordered_map<unsigned int, unsigned int, RawHasher<unsigned int>> cachedFns;
    auto entry = cachedFns.find(module);
    if (entry != cachedFns.end()) return entry->second;
    const auto address = GetModuleExport(GetCachedModuleInfo(module).base, 0x8e46b8b4, true);
    cachedFns[module] = address;
    return address;
}

void* GetModuleInterface(unsigned int module, unsigned int name) {
    struct InterfaceReg {
        void* (__cdecl *create)();
        const char* name;
        InterfaceReg* next;
    };
    auto fn = GetCachedCreateInterfaceFn(module);
    unsigned int prologue;
    std::memcpy(&prologue, reinterpret_cast<const void*>(fn), sizeof(prologue));
    unsigned int operand = fn + 3;
    if ((prologue & 0xff) == 0xe9) operand = GetCallAddress(fn) + 3;
    else if (prologue == 0x5dec8b55) operand = GetCallAddress(fn + 4) + 6;
    else if (prologue == 0x8b575655) operand = fn + 5;
    else if (prologue == 0x56ec8b55) operand = fn + 6;

    InterfaceReg** head;
    std::memcpy(&head, reinterpret_cast<const void*>(operand), sizeof(head));
    InterfaceReg* best = nullptr;
    int bestVersion = 0;
    for (auto* entry = *head; entry; entry = entry->next) {
        if (Crc32Str(entry->name) == name) return entry->create();
        const char* suffix = entry->name;
        while (*suffix && (*suffix < '0' || *suffix > '9')) ++suffix;
        if (Crc32(entry->name, suffix - entry->name) == name) {
            const int version = std::atoi(suffix);
            if (version > bestVersion) {
                best = entry;
                bestVersion = version;
            }
        }
    }
    if (best) return best->create();
    ErrorHandler("Generic");
    return nullptr;
}

NetworkStringTableContainer* NetworkStringTableContainer::s_ptr = GetDynamic();
NetworkStringTableContainer* NetworkStringTableContainer::GetDynamic() {
    return static_cast<NetworkStringTableContainer*>(GetModuleInterface(0x65b679de, 0x33127a1d));
}
IFileSystem* IFileSystem::s_ptr = GetDynamic();
IFileSystem* IFileSystem::Get() { return s_ptr; }
IFileSystem* IFileSystem::GetDynamic() {
    return static_cast<IFileSystem*>(GetModuleInterface(0x4c02a891, 0xb901853b));
}
}
