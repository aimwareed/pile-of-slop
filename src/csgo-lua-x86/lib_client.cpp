#include "lib_client.hpp"
#include "cls_playerinfo.hpp"
#include "../csgo-x86/cheatsecurity.hpp"
#include "../aw-lua-x86/cls_vector3.hpp"
#include "../aw-core-x86/errorhandler.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/convar.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-x86/esp_overlay.hpp"
#include <cstring>

namespace aw::csgo::lua {
using aw::lua::State;

void LibClient::Init(aw::lua::Context* owner) {
    LibraryBase::Init(owner);
    events = static_cast<hk::GameEventManager*>(GetModuleSystem()->FindModuleInternal(
        TypedObject<hk::GameEventManager, ModuleBase>::__typedIndex));
    if (!events) ErrorHandler("Generic");
    BeginTable("client");
    AddCFunction("Command", BindThunk<&LibClient::Command>);
    AddCFunction("ChatSay", BindThunk<&LibClient::ChatSay>);
    AddCFunction("ChatTeamSay", BindThunk<&LibClient::ChatTeamSay>);
    AddCFunction("WorldToScreen", BindThunk<&LibClient::WorldToScreen>);
    AddCFunction("AllowListener", BindThunk<&LibClient::AllowListener>);
    AddCFunction("GetPlayerNameByIndex", BindThunk<&LibClient::GetPlayerNameByIndex>);
    AddCFunction("GetPlayerInfo", BindThunk<&LibClient::GetPlayerInfo>);
    AddCFunction("GetPlayerNameByUserID", BindThunk<&LibClient::GetPlayerNameByUserID>);
    AddCFunction("GetLocalPlayerIndex", BindThunk<&LibClient::GetLocalPlayerIndex>);
    AddCFunction("GetPlayerIndexByUserID", BindThunk<&LibClient::GetPlayerIndexByUserID>);
    AddCFunction("SetConVar", BindThunk<&LibClient::SetConVar>);
    AddCFunction("GetConVar", BindThunk<&LibClient::GetConVar>);
    EndTable();
}

void LibClient::Command(State& state) {
    auto* engine = sdk::EngineClient::Get();
    if (state.GetArgCount() < 1) return;
    const char* command = state.GetString(1).data();
    if (!command) command = "";
    if (std::strstr(command, "say")) {
        state.Error("Use client.ChatSay and client.ChatTeamSay for chat messages.");
        return;
    }
    if (state.GetArgCount() == 2 && state.GetBoolean(2))
        engine->vtable->clientCmdUnrestricted(engine, command, false);
    else
        engine->vtable->clientCmd(engine, command);
}

void LibClient::MakeSayCommandSafe(char* command) {
    for (; *command; ++command) {
        if (*command == '\n' || *command == '\r' || *command == '"' || *command == ';')
            *command = ' ';
    }
}
void LibClient::ChatSay(State& state) {
    if (state.GetArgCount() != 1) return;
    auto command = "say " + std::string(state.GetString(1));
    MakeSayCommandSafe(command.data());
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->clientCmd(engine, command.c_str());
}
void LibClient::ChatTeamSay(State& state) {
    if (state.GetArgCount() != 1) return;
    auto command = "say_team " + std::string(state.GetString(1));
    MakeSayCommandSafe(command.data());
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->clientCmd(engine, command.c_str());
}
void LibClient::AllowListener(State& state) {
    if (state.GetArgCount() != 1) return;
    auto name = state.GetString(1);
    if (!name.empty()) events->AllowListener(name);
}
void LibClient::GetLocalPlayerIndex(State& state) {
    auto* engine = sdk::EngineClient::Get();
    state.PushInteger(engine->vtable->getLocalPlayer(engine));
}
void LibClient::GetPlayerIndexByUserID(State& state) {
    if (state.GetArgCount() != 1) return;
    const int userID = state.GetInteger(1);
    auto* engine = sdk::EngineClient::Get();
    state.PushInteger(engine->vtable->getPlayerForUserID(engine, userID));
}

namespace {
bool readPlayerInfo(int index, sdk::PlayerInfo& info) {
    auto* engine = sdk::EngineClient::Get();
    return engine->vtable->getPlayerInfo(engine, index, &info);
}
void pushPlayerName(State& state, int index) {
    sdk::PlayerInfo info;
    if (readPlayerInfo(index, info)) state.PushString(std::string(info.name));
}
}
void LibClient::GetPlayerNameByIndex(State& state) {
    if (state.GetArgCount() == 1) pushPlayerName(state, state.GetInteger(1));
}
void LibClient::GetPlayerNameByUserID(State& state) {
    if (state.GetArgCount() != 1) return;
    const int userID = state.GetInteger(1);
    auto* engine = sdk::EngineClient::Get();
    pushPlayerName(state, engine->vtable->getPlayerForUserID(engine, userID));
}
void LibClient::GetPlayerInfo(State& state) {
    if (state.GetArgCount() != 1) return;
    sdk::PlayerInfo player;
    if (!readPlayerInfo(state.GetInteger(1), player)) return;
    auto* result = new LuaPlayerInfo;
    ToLuaPlayerInfo(&player, result);
    ClsPlayerInfo::Push(state, result);
}

namespace {
sdk::ConVar* getConVarArgument(State& state) {
    const auto name = state.GetString(1);
    auto* variable = sdk::GetConVarByString(name.data() ? name.data() : "");
    if (!variable) state.Error("ConVar not found");
    return variable;
}

void setResolvedConVar(State& state, sdk::ConVar& variable) {
    if ((state.GetArgCount() < 3 || !state.GetBoolean(3)) &&
        mod::g_cheatSecurity->IsAntiUntrusted() && (variable.SilentGetFlags() & 0x4000))
        state.Error("ConVar is cheat protected");
    const auto value = state.GetString(2);
    variable.SetValue(value.data());
}
}

void LibClient::GetConVar(State& state) {
    if (state.GetArgCount() < 1) return;
    auto* variable = getConVarArgument(state);
    if (!variable) return;
    if (const char* text = variable->SilentGetString()) state.PushString(text);
    else state.PushNumber(variable->SilentGetFloat());
}

void LibClient::SetConVar(State& state) {
    if (state.GetArgCount() < 2) return;
    if (auto* variable = getConVarArgument(state)) setResolvedConVar(state, *variable);
}

void LibClient::WorldToScreen(State& state) {
    if (state.GetArgCount() < 1) return;
    auto* point = aw::lua::ClsVector3::GetInstance()->Get(state.L(), state.GetRetCount() + 1);
    float x, y;
    if (point && mod::g_espOverlay && mod::g_espOverlay->WorldToScreen(*point, &x, &y)) {
        state.PushNumber(x);
        state.PushNumber(y);
    }
}
} // namespace aw::csgo::lua
