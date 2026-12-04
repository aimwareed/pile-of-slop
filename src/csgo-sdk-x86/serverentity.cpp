#include "serverentity.hpp"
#include "globalvars.hpp"
#include <cstddef>

namespace aw::csgo::sdk {
namespace {
struct ServerUnknown {
    struct VTable {
        void* slots0to4[5];
        ServerEntity* (__thiscall *getBaseEntity)(ServerUnknown*);
    };
    const VTable* vtable;
};
struct Edict {
    unsigned int flags;
    std::byte fields4[8];
    ServerUnknown* unknown;
};
struct ServerGlobals {
    std::byte fields0[96];
    Edict* edicts;
};
}

ServerEntity* GetServerEntity(int index) {
    auto* globals = *reinterpret_cast<ServerGlobals**>(GlobalVars::s_serverGlobalVars);
    if (!globals || !globals->edicts) return nullptr;
    auto& edict = globals->edicts[index];
    if ((edict.flags & 2) || !edict.unknown) return nullptr;
    return edict.unknown->vtable->getBaseEntity(edict.unknown);
}

void ServerEntity::Init() {}
}
