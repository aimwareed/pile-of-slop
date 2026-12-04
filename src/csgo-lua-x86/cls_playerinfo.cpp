#include "cls_playerinfo.hpp"

namespace aw::csgo::lua {
void ToLuaPlayerInfo(sdk::PlayerInfo* player, LuaPlayerInfo* info) {
    info->xuid = static_cast<int>(player->xuid);
    info->name = player->name;
    info->userID = player->userID;
    info->guid = player->guid;
    info->friendsID = player->friendsID;
    info->friendsName = player->friendsName;
    info->fakeplayer = player->fakeplayer;
    info->ishltv = player->ishltv;
}

void ClsPlayerInfo::Init(aw::lua::Context* owner) {
    Class::Init(owner);
    name = "PlayerInfo";
    metamethods["__gc"] = Method<ClsPlayerInfo, &ClsPlayerInfo::__gc>;
    AddProperty<&LuaPlayerInfo::xuid>("xuid");
    AddProperty<&LuaPlayerInfo::name>("name");
    AddProperty<&LuaPlayerInfo::userID>("userID");
    AddProperty<&LuaPlayerInfo::guid>("guid");
    AddProperty<&LuaPlayerInfo::friendsID>("friendsID");
    AddProperty<&LuaPlayerInfo::friendsName>("friendsName");
    AddProperty<&LuaPlayerInfo::fakeplayer>("fakeplayer");
    AddProperty<&LuaPlayerInfo::ishltv>("ishltv");
    AddProperty<&LuaPlayerInfo::name>("Name");
    AddProperty<&LuaPlayerInfo::userID>("UserID");
    AddProperty<&LuaPlayerInfo::friendsID>("SteamID");
    AddProperty<&LuaPlayerInfo::fakeplayer>("IsBot");
    AddProperty<&LuaPlayerInfo::ishltv>("IsGOTV");
}
void ClsPlayerInfo::__gc(LuaPlayerInfo* info, aw::lua::State&) { delete info; }
} // namespace aw::csgo::lua
