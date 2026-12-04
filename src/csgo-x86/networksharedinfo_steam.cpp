#include "networksharedinfo.hpp"
#include "common_ui.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"

namespace aw {
template<> csgo::mod::NetworkSharedInfo* ModuleWithFactory<csgo::mod::NetworkSharedInfo>::CreateModule() {
    return new csgo::mod::impl::NetworkSharedInfo();
}
}

namespace aw::csgo::mod::impl {
NetworkSharedInfo::NetworkSharedInfo() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &NetworkSharedInfo::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetworkSharedInfo::OnFrameEnd);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetworkSharedInfo::OnSteamSession);
}

void NetworkSharedInfo::OnFrameEnd(hk::FrameEnd&) {
    const bool enabled = g_menuVisuals->IsMasterEnabled() && g_menuVisualsOther->sharedEsp->GetValue() > 0;
    if (stopping.load()) return;
    if (!initialized) {
        initialized = true;
        const auto module = GetModuleBase(0x24e52d60, false, true);
        const auto getMessages = reinterpret_cast<sdk::SteamNetworkingMessages* (__cdecl*)()>(
            GetModuleExport(module, 0xbe62f10e, true));
        const auto getUtils = reinterpret_cast<sdk::SteamNetworkingUtils* (__cdecl*)()>(
            GetModuleExport(module, 0x1a376cda, true));
        messages = getMessages();
        utils = getUtils();
    }
    if (enabled) {
        RegisterCallbacks();
        NetworkUpdate();
    } else {
        UnRegisterCallbacks();
    }
}

void NetworkSharedInfo::OnUnhook(CommonUnhook&) {
    stopping.exchange(1);
}

void NetworkSharedInfo::RegisterCallbacks() {
    if (initialized && !registered) {
        auto callback = &OnSessionRequest;
        utils->vtable->setConfigValue(utils, 204, 1, 0, 5, &callback);
        registered = true;
    }
}

void NetworkSharedInfo::UnRegisterCallbacks() {
    if (initialized && registered) {
        decltype(&OnSessionRequest) callback = nullptr;
        utils->vtable->setConfigValue(utils, 204, 1, 0, 5, &callback);
        registered = false;
    }
}

void NetworkSharedInfo::OnSessionRequest(sdk::SteamNetworkingMessagesSessionRequest_t* request) {
    SteamNetworkingSession event;
    event.request = request;
    GetModuleSystem()->RunCallbacks(event);
}

void NetworkSharedInfo::OnSteamSession(SteamNetworkingSession& event) {
    const auto& remote = event.request->remote;
    const auto account = static_cast<std::uint32_t>(remote.GetSteamID());
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        sdk::PlayerInfo info;
        auto* engine = sdk::EngineClient::Get();
        if (engine->vtable->getPlayerInfo(engine, i, &info) && !info.fakeplayer &&
            static_cast<std::uint32_t>(info.friendsID) == account) {
            messages->vtable->acceptSession(messages, remote);
            break;
        }
    }
}

void NetworkSharedInfo::NetworkUpdate() {
    playerResource = sdk::PlayerResource::Get();
    localPlayer = sdk::GetLocalPlayer();
    auto* engine = sdk::EngineClient::Get();
    localIndex = engine->vtable->getLocalPlayer(engine);
    localTeam = playerResource ? playerResource->Team(localIndex) : 0;
    if (localPlayer && playerResource) {
        SendSteamMessages();
        ProcessSteamMessages();
    }
}

void NetworkSharedInfo::ProcessSteamMessage(sdk::SteamNetworkingMessage_t* message) {
    int& count = received[message->peer.GetSteamID()];
    if (count <= 12) {
        ++count;
        ProcessMessageData(message->data, message->size);
    }
}

void NetworkSharedInfo::ProcessSteamMessages() {
    const double now = GetRealTime();
    if (now > lastReset + 1.0) {
        lastReset = now;
        received.clear();
    }
    sdk::SteamNetworkingMessage_t* batch[32];
    const int count = messages->vtable->receive(messages, 1, batch, 32);
    for (int i = 0; i < count; ++i) {
        auto* message = batch[i];
        ProcessSteamMessage(message);
        message->release(message);
    }
}

void NetworkSharedInfo::SendSteamMessages() {
    const double now = GetRealTime();
    if (now >= lastSend + 0.125) {
        lastSend = now;
        SendPlayerInfos();
    }
}

void NetworkSharedInfo::SendPlayerInfos() {
    NetworkSharedFilter filter{g_menuVisualsOther->sharedEsp->GetValue() == 1};
    msg::NetworkSharedPlayerList list{sdk::GetClientState()->serverTick, {}};
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        auto* player = sdk::GetCSPlayer(i);
        if (!player || i == localIndex || player->networkable.vtable->isDormant(&player->networkable)
            || !player->IsAlive() || (filter.teamOnly && playerResource->Team(i) == localTeam))
            continue;
        const auto& origin = player->vtable->getAbsOrigin(player);
        list.players.values.push_back({
            static_cast<std::uint8_t>(i), static_cast<std::int16_t>(static_cast<int>(origin.x)),
            static_cast<std::int16_t>(static_cast<int>(origin.y)), static_cast<std::int16_t>(static_cast<int>(origin.z))
        });
    }
    if (!list.players.values.empty()) SendMessage(filter, list);
}

void NetworkSharedInfo::SendMessageData(NetworkSharedFilter& filter, const unsigned char* bytes, unsigned size) {
    SendSteamMessage(filter, bytes, size);
}

void NetworkSharedInfo::SendSteamMessage(NetworkSharedFilter& filter, const unsigned char* bytes, unsigned size) {
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        if (i == localIndex || (filter.teamOnly && playerResource->Team(i) != localTeam)) continue;
        auto* engine = sdk::EngineClient::Get();
        sdk::PlayerInfo info;
        if (!engine->vtable->getPlayerInfo(engine, i, &info) || info.fakeplayer) continue;
        sdk::SteamNetworkingIdentity remote{};
        remote.type = 16;
        remote.size = sizeof(remote.steamID);
        remote.steamID = 0x0110000100000000ull | static_cast<std::uint32_t>(info.friendsID);
        messages->vtable->send(messages, remote, bytes, size, 0, 1);
    }
}
}
