#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include <array>

namespace aw::csgo::hk { struct PostNetworkDataReceived; }
namespace aw::csgo::mod {
enum class LatencyType { Measured, Smoothed };
struct LatencyInfo { float time, jitter; int ticks; };
class ClientServerNetInfo : public Module<ClientServerNetInfo> {
public:
    virtual LatencyInfo& GetLatencyInfo(LatencyType) = 0;
    virtual float GetLatencyTime(LatencyType) = 0;
    virtual float GetLatencyJitter(LatencyType) = 0;
    virtual int GetLatencyTicks(LatencyType) = 0;
    virtual float GetOutgoingLatency() = 0;
    virtual float GetIncomingLatency() = 0;
};
extern ClientServerNetInfo* g_networkInfo;
namespace impl {
class ClientServerNetInfo : public mod::ClientServerNetInfo {
public:
    ClientServerNetInfo();
    LatencyInfo& GetLatencyInfo(LatencyType) override;
    float GetLatencyTime(LatencyType) override;
    float GetLatencyJitter(LatencyType) override;
    int GetLatencyTicks(LatencyType) override;
    float GetOutgoingLatency() override;
    float GetIncomingLatency() override;
private:
    void CalcLatency(), OnPostNetworkDataReceived(hk::PostNetworkDataReceived&);
    int field8 = 0;
    float incoming = 0, outgoing = 0;
    std::array<LatencyInfo, 2> latency{};
    bool field44 = false;
    int field48 = 0;
};
}
}
namespace aw {
template<> csgo::mod::ClientServerNetInfo* ModuleWithFactory<csgo::mod::ClientServerNetInfo>::CreateModule();
}
