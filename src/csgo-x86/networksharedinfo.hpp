#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-net-x86/buffer.hpp"
#include "../csgo-sdk-x86/steamnetworking.hpp"
#include <atomic>
#include <cstdint>
#include <map>
#include <vector>

namespace aw::msg {
struct NetworkSharedPlayer {
    std::uint8_t index;
    std::int16_t x, y, z;
};
static_assert(sizeof(NetworkSharedPlayer) == 8);
template<class T, unsigned Limit>
struct Vector {
    std::vector<T> values;
};
struct NetworkSharedPlayerList {
    int serverTick;
    Vector<NetworkSharedPlayer, 64> players;
};
template<class T, unsigned Limit>
net::Buffer& operator>>(net::Buffer&, Vector<T, Limit>&);
template<> net::Buffer& operator>>(net::Buffer&, Vector<NetworkSharedPlayer, 64>&);
}

namespace aw::csgo::hk { struct FrameEnd; }
namespace aw::csgo::sdk { class CSPlayer; class PlayerResource; }
namespace aw::csgo::mod {
class NetworkSharedInfo : public Module<NetworkSharedInfo> {};
namespace impl {
struct NetworkSharedFilter { bool teamOnly; };
struct SteamNetworkingSession : TypedObject<SteamNetworkingSession, CallbackVars> {
    sdk::SteamNetworkingMessagesSessionRequest_t* request;
};
class NetworkSharedInfo : public mod::NetworkSharedInfo {
public:
    NetworkSharedInfo();
protected:
    void OnUnhook(CommonUnhook&);
    void OnFrameEnd(hk::FrameEnd&);
    static void OnSessionRequest(sdk::SteamNetworkingMessagesSessionRequest_t*);
    void OnSteamSession(SteamNetworkingSession&);
    void RegisterCallbacks();
    void UnRegisterCallbacks();
    void NetworkUpdate();
    void SendPlayerInfos();
    template<class T> void SendMessage(NetworkSharedFilter&, T&);
    void SendMessageData(NetworkSharedFilter&, const unsigned char*, unsigned);
    void SendSteamMessage(NetworkSharedFilter&, const unsigned char*, unsigned);
    void SendSteamMessages();
    void ProcessSteamMessages();
    void ProcessSteamMessage(sdk::SteamNetworkingMessage_t*);
    void ProcessMessageData(unsigned char*, unsigned);
    void ProcessPlayerInfo(msg::NetworkSharedPlayerList&);
    void EncryptData(unsigned key, unsigned char*, unsigned);
    void DecryptData(unsigned key, unsigned char*, unsigned);
private:
    int field8 = 0;
    sdk::CSPlayer* localPlayer = nullptr;
    int localIndex = 0, localTeam = 0;
    sdk::PlayerResource* playerResource = nullptr;
    double lastSend = 0;
    std::map<std::uint64_t, int> received;
    double lastReset = 0;
    bool initialized = false, registered = false;
    sdk::SteamNetworkingMessages* messages = nullptr;
    sdk::SteamNetworkingUtils* utils = nullptr;
    std::atomic<int> stopping{0};
};
template<> void NetworkSharedInfo::SendMessage(NetworkSharedFilter&, msg::NetworkSharedPlayerList&);
}
}
namespace aw {
template<> csgo::mod::NetworkSharedInfo* ModuleWithFactory<csgo::mod::NetworkSharedInfo>::CreateModule();
}
