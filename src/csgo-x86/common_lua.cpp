#include "common_modules.hpp"
#include "localmove.hpp"
#include "../aw-lua-x86/lib_callbacks.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-lua-x86/cls_drawmodelctx.hpp"
#include "../csgo-lua-x86/cls_entity.hpp"
#include "../csgo-lua-x86/cls_espbuilder.hpp"
#include "../csgo-lua-x86/cls_gameevent.hpp"
#include "../csgo-lua-x86/cls_material.hpp"
#include "../csgo-lua-x86/cls_playerinfo.hpp"
#include "../csgo-lua-x86/cls_stringcmd.hpp"
#include "../csgo-lua-x86/cls_trace.hpp"
#include "../csgo-lua-x86/cls_usercmd.hpp"
#include "../csgo-lua-x86/cls_usermessage.hpp"
#include "../csgo-lua-x86/lib_cheat.hpp"
#include "../csgo-lua-x86/lib_client.hpp"
#include "../csgo-lua-x86/lib_engine.hpp"
#include "../csgo-lua-x86/lib_entities.hpp"
#include "../csgo-lua-x86/lib_globals.hpp"
#include "../csgo-lua-x86/lib_materials.hpp"
#include "../csgo-lua-x86/lib_panorama.hpp"
#include <array>

namespace aw::csgo::sdk {
std_string* (__thiscall *std_string_assign)(std_string*, void*, unsigned);
}

namespace aw::csgo::mod::impl {
using aw::lua::LibCallbacks;
namespace {
constexpr std::array<const char*, 4> drawEvents{"DrawModel", "DrawModelBacktrack", "DrawModelGhost", "DrawModelOnShot"};
}
class CommonLua : public mod::CommonLua {
public:
    CommonLua();
    unsigned GetDrawModelCallbacks(bool normal, bool backtrack, bool ghost, bool onShot) override;
protected:
    void OnRegisterAPI(aw::lua::RegisterAPI&);
    void OnPreMove(LocalPreMove& event);
    void OnCreateMove(LocalPostMove& event);
    void OnDrawChamsModel(DrawChamsModel& event);
    void OnGameEvent(hk::GameEvent& event);
    void OnParseNetMsg(hk::ParseNetMsg& event);
    void OnSendNetMsg(hk::SendNetMsg& event);
private:
    int fields8[4]{};
    int frame = 0;
    std::array<unsigned, 4> drawCounts{};
};

CommonLua::CommonLua() {
    auto* system = GetModuleSystem();
    auto listen = [&](auto fn, int priority) { system->RegisterCallback(this, priority, CallbackFlags::Default, fn); };
    listen(&CommonLua::OnRegisterAPI, 0);
    listen(&CommonLua::OnPreMove, 1000000);
    listen(&CommonLua::OnCreateMove, 1000000);
    listen(&CommonLua::OnDrawChamsModel, -1000000);
    listen(&CommonLua::OnGameEvent, 0);
    listen(&CommonLua::OnParseNetMsg, 1);
    listen(&CommonLua::OnSendNetMsg, -100);
}

void CommonLua::OnRegisterAPI(aw::lua::RegisterAPI&) {
    g_lua->RegisterLibrary<lua::LibCheat>();
    g_lua->RegisterLibrary<lua::LibGlobalVars>();
    g_lua->RegisterLibrary<lua::LibClient>();
    g_lua->RegisterLibrary<lua::LibMaterials>();
    g_lua->RegisterLibrary<lua::LibEngine>();
    g_lua->RegisterLibrary<lua::LibEntities>();
    g_lua->RegisterLibrary<lua::LibPanorama>();
    g_lua->RegisterClass<lua::ClsPlayerInfo>();
    g_lua->RegisterClass<lua::ClsUserCmd>();
    g_lua->RegisterClass<lua::ClsMaterial>();
    g_lua->RegisterClass<lua::ClsDrawModelContext>();
    g_lua->RegisterClass<lua::ClsEntity>();
    g_lua->RegisterClass<lua::ClsGameEvent>();
    g_lua->RegisterClass<lua::ClsEspBuilder>();
    g_lua->RegisterClass<lua::ClsUserMessage>();
    g_lua->RegisterClass<lua::ClsStringCmd>();
    g_lua->RegisterClass<lua::ClsPlane>();
    g_lua->RegisterClass<lua::ClsSurface>();
    g_lua->RegisterClass<lua::ClsTrace>();
}

unsigned CommonLua::GetDrawModelCallbacks(bool normal, bool backtrack, bool ghost, bool onShot) {
    int current = sdk::GlobalVars::Client().framecount;
    if (frame != current) {
        frame = current;
        for (unsigned i = 0; i < drawEvents.size(); ++i)
            drawCounts[i] = LibCallbacks::GetInstance()->GetCallbackCount(drawEvents[i]);
    }
    return (normal ? drawCounts[0] : 0) + (backtrack ? drawCounts[1] : 0)
         + (ghost ? drawCounts[2] : 0) + (onShot ? drawCounts[3] : 0);
}

void CommonLua::OnPreMove(LocalPreMove& event) {
    lua::UserCmdEx command(*event.command, event.sendPacket);
    LibCallbacks::GetInstance()->Run("PreMove", &command);
}
void CommonLua::OnCreateMove(LocalPostMove& event) {
    lua::UserCmdEx command(*event.command, event.sendPacket);
    LibCallbacks::GetInstance()->Run("CreateMove", &command);
    LibCallbacks::GetInstance()->Run("PostMove", &command);
}
void CommonLua::OnDrawChamsModel(DrawChamsModel& event) {
    auto index = static_cast<unsigned>(event.type);
    if (index < drawEvents.size())
        LibCallbacks::GetInstance()->Run(drawEvents[index], &event);
}
void CommonLua::OnGameEvent(hk::GameEvent& event) {
    LibCallbacks::GetInstance()->Run("FireGameEvent", event.event);
}
void CommonLua::OnParseNetMsg(hk::ParseNetMsg& event) {
    auto* msg = event.message;
    if (msg->vtable->getType(msg) != 23) return;
    auto* user = static_cast<sdk::SvcUserMessage*>(msg);
    auto bytes = user->payload->View();
    sdk::UserMessage userMessage(bytes.data(), bytes.size(), user->id);
    LibCallbacks::GetInstance()->Run("DispatchUserMessage", &userMessage);
}
void CommonLua::OnSendNetMsg(hk::SendNetMsg& event) {
    auto* msg = event.message;
    if (msg->vtable->getType(msg) != 5) return;
    auto* payload = static_cast<sdk::StringNetMessage*>(msg)->payload;
    lua::StringCmd command{std::string(payload->View())};
    auto original = command.command;
    LibCallbacks::GetInstance()->Run("SendStringCmd", &command);
    if (command.command == original) return;
    if (command.command.empty()) event.send = false;
    else sdk::std_string_assign(payload, command.command.data(), command.command.size());
}
}

namespace aw {
template<> csgo::mod::CommonLua* ModuleWithFactory<csgo::mod::CommonLua>::CreateModule() {
    return new csgo::mod::impl::CommonLua();
}
}
