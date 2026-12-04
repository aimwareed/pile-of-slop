#include "hud.hpp"
#include "engineclient.hpp"
#include "baseplayer.hpp"
#include "serverentity.hpp"
#include "sdk.hpp"
#include "sdk_cvars.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/x86rel.hpp"
#include <cstring>

namespace aw::csgo::sdk {
float (__cdecl *RandomFloat)(float, float);
int* g_smokeGrenades;
bool* g_bPreventRent;

PanoramaHudElement* FindHudElement(const char* name) {
    using Find = PanoramaHudElement* (__thiscall *)(void*, const char*);
    static const auto reference = FindPattern(clientdll.textStart, clientdll.textSize,
        {0xb9, 0x00, 0x00, 0x00, 0x00, 0xe8, 0x00, 0x00, 0x00, 0x00, 0x85, 0xc0,
         0x74, 0x00, 0xff, 0x75, 0x00, 0x8d, 0x48, 0x00, 0xe8, 0x00, 0x00, 0x00,
         0x00, 0x59, 0x5d, 0xc3, 0xb0, 0x00, 0x59, 0x5d, 0xc3},
        {0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
         0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0xff, 0x00, 0xff, 0x00, 0x00, 0x00,
         0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0xff, 0xff, 0xff}, true);
    static void* hud = [] {
        void* owner;
        std::memcpy(&owner, reinterpret_cast<const void*>(reference + 1), sizeof(owner));
        return owner;
    }();
    static auto find = reinterpret_cast<Find>(GetCallAddress(reference + 5));
    return find(hud, name);
}

void ForceFullUpdate() {
    auto* engine = EngineClient::Get();
    if (!engine->vtable->isPlayingDemo(engine))
        static_cast<ConCommand*>(cl_fullupdate.command)->callback();
}

bool IsLocalPlayerAlive() {
    auto* player = GetLocalPlayer();
    return player && player->IsAlive() && player->Property<unsigned char>(BaseEntity::__prop_GetMoveType) != 10;
}

bool IsHostingLan() {
    auto* player = GetLocalPlayer();
    if (!player) return false;
    auto& networkable = player->networkable;
    return GetServerEntity(networkable.vtable->entityIndex(&networkable)) != nullptr;
}
}
