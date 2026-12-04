#pragma once
#include <cstddef>
#include <cstdint>

namespace aw::csgo::sdk {
struct PlayerInfo {
    std::byte fields0[8];
    std::uint64_t xuid;
    char name[128];
    int userID;
    char guid[33];
    int friendsID;
    char friendsName[128];
    bool fakeplayer, ishltv;
    // GetPlayerInfo's x86 caller provides 0x240 bytes. The tail is opaque here.
    std::byte fields318[0x240 - 318];
};
static_assert(offsetof(PlayerInfo, friendsID) == 184 && offsetof(PlayerInfo, ishltv) == 317);
static_assert(sizeof(PlayerInfo) == 0x240);
} // namespace aw::csgo::sdk
