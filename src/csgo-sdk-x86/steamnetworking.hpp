#pragma once
#include <cstddef>
#include <cstdint>

namespace aw::csgo::sdk {
// The Steam messages interface in this x86 build uses four-byte packing.
#pragma pack(push, 4)
struct SteamNetworkingIdentity {
    int type, size;
    std::uint64_t steamID;
    std::byte rest[120];

    std::uint64_t GetSteamID() const { return type == 16 ? steamID : 0; }
};
struct SteamNetworkingMessagesSessionRequest_t {
    SteamNetworkingIdentity remote;
};
struct SteamNetworkingMessage_t {
    unsigned char* data;
    int size;
    unsigned int connection;
    SteamNetworkingIdentity peer;
    std::byte fields148[32];
    void (__cdecl *release)(SteamNetworkingMessage_t*);
};
#pragma pack(pop)
static_assert(sizeof(SteamNetworkingIdentity) == 136);
#if UINTPTR_MAX == UINT32_MAX
static_assert(offsetof(SteamNetworkingMessage_t, release) == 180);
#endif

struct SteamNetworkingMessages {
    struct VTable {
        int (__thiscall *send)(SteamNetworkingMessages*, const SteamNetworkingIdentity&, const void*, unsigned, int, int);
        int (__thiscall *receive)(SteamNetworkingMessages*, int, SteamNetworkingMessage_t**, int);
        bool (__thiscall *acceptSession)(SteamNetworkingMessages*, const SteamNetworkingIdentity&);
    };
    const VTable* vtable;
};
struct SteamNetworkingUtils {
    struct VTable {
        void* slots0to15[16];
        bool (__thiscall *setConfigValue)(SteamNetworkingUtils*, int, int, std::intptr_t, int, const void*);
    };
    const VTable* vtable;
};
}
