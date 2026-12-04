#include "convar.hpp"
#include "interface.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/thread.hpp"
#include <cstring>

namespace aw::csgo::sdk {
CVar* CVar::s_ptr = GetDynamic();
CVar* CVar::Get() { return s_ptr; }
CVar* CVar::GetDynamic() {
    return static_cast<CVar*>(GetModuleInterface(0x9be0c558, 0xaba2af1d));
}

ConVar* GetConVar(unsigned int hash) {
    for (;;) {
        auto* cvars = CVar::Get();
        auto* it = cvars->vtable->factoryInternalIterator(cvars);
        ConCommandBase* match = nullptr;
        for (it->vtable->first(it); it->vtable->isValid(it); it->vtable->next(it)) {
            auto* entry = it->vtable->get(it);
            if (entry && Crc32Str(entry->GetName()) == hash) match = entry;
        }
        if (match) return static_cast<ConVar*>(match);
        ThreadSleep(100);
    }
}

ConVar* GetConVarByString(const char* name) {
    auto* cvars = CVar::Get();
    auto* it = cvars->vtable->factoryInternalIterator(cvars);
    for (it->vtable->first(it); it->vtable->isValid(it); it->vtable->next(it)) {
        auto* entry = it->vtable->get(it);
        if (entry && _stricmp(entry->GetName(), name) == 0) return static_cast<ConVar*>(entry);
    }
    return nullptr;
}

void UnlockConVars() {
    auto* cvars = CVar::Get();
    auto* it = cvars->vtable->factoryInternalIterator(cvars);
    it->vtable->first(it);
    while (it->vtable->isValid(it)) {
        auto* variable = it->vtable->get(it);
        if (variable) {
            int flags = variable->SilentGetFlags();
            if (flags & 0x12) flags = (flags & 0x7fffffed) | 0x80000000;
            variable->SilentSetFlags(flags);
        }
        it->vtable->next(it);
    }
}
}
