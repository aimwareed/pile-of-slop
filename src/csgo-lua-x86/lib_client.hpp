#pragma once
#include "../aw-lua-x86/library.hpp"

namespace aw::csgo::hk { class GameEventManager; }
namespace aw::csgo::sdk { class ConVar; }
namespace aw::csgo::lua {
class LibClient : public aw::lua::Library<LibClient> {
public:
    void Init(aw::lua::Context* owner) override;
protected:
    void AllowListener(aw::lua::State& state);
    void ChatSay(aw::lua::State& state);
    void ChatTeamSay(aw::lua::State& state);
    void MakeSayCommandSafe(char* command);
    void Command(aw::lua::State& state);
    void WorldToScreen(aw::lua::State& state);
    void GetConVar(aw::lua::State& state);
    void SetConVar(aw::lua::State& state);
    void GetLocalPlayerIndex(aw::lua::State& state);
    void GetPlayerIndexByUserID(aw::lua::State& state);
    void GetPlayerNameByIndex(aw::lua::State& state);
    void GetPlayerNameByUserID(aw::lua::State& state);
    void GetPlayerInfo(aw::lua::State& state);
private:
    void SetResolvedConVar(aw::lua::State& state, sdk::ConVar& variable);
    hk::GameEventManager* events;
};
}
