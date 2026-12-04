#pragma once
#include "../aw-lua-x86/class.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"

namespace aw::csgo::lua {
struct LuaPlayerInfo {
    int xuid;
    std::string name;
    int userID;
    std::string guid;
    int friendsID;
    std::string friendsName;
    bool fakeplayer, ishltv;
};
void ToLuaPlayerInfo(sdk::PlayerInfo* player, LuaPlayerInfo* info);
class ClsPlayerInfo : public aw::lua::Class<ClsPlayerInfo, LuaPlayerInfo, false> {
public:
    void Init(aw::lua::Context* owner) override;
    void __gc(LuaPlayerInfo* info, aw::lua::State& state);
};
} // namespace aw::csgo::lua
