#include "clientservernetinfo.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include <cmath>

namespace aw {
template<> csgo::mod::ClientServerNetInfo* ModuleWithFactory<csgo::mod::ClientServerNetInfo>::CreateModule() {
    return new csgo::mod::impl::ClientServerNetInfo();
}
}
namespace aw::csgo::mod {
ClientServerNetInfo* g_networkInfo;
namespace impl {
ClientServerNetInfo::ClientServerNetInfo() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, -1, CallbackFlags::Default,
                                                      &ClientServerNetInfo::OnPostNetworkDataReceived);
}
LatencyInfo& ClientServerNetInfo::GetLatencyInfo(LatencyType type) {
    return latency[type == LatencyType::Measured ? 0 : 1];
}
float ClientServerNetInfo::GetLatencyTime(LatencyType type) { return GetLatencyInfo(type).time; }
float ClientServerNetInfo::GetLatencyJitter(LatencyType type) { return GetLatencyInfo(type).jitter; }
int ClientServerNetInfo::GetLatencyTicks(LatencyType type) { return GetLatencyInfo(type).ticks; }
float ClientServerNetInfo::GetOutgoingLatency() { return outgoing; }
float ClientServerNetInfo::GetIncomingLatency() { return incoming; }
void ClientServerNetInfo::CalcLatency() {
    auto* channel = sdk::GetNetChan();
    if (!channel) return;
    const auto& frames = channel->GetDataFlow(0)->frames;
    float mean = 0, deviation = 0;
    int count = 0;
    for (const auto& frame : frames) {
        if (frame.valid && frame.latency != -1) {
            mean += frame.latency;
            ++count;
        }
    }
    if (count) mean /= count;
    for (const auto& frame : frames) {
        if (frame.valid && frame.latency != -1) deviation += std::fabs(frame.latency - mean);
    }
    if (count) deviation /= count;
    const int rate = static_cast<int>(1 / sdk::GlobalVars::Client().interval_per_tick);
    auto& measured = GetLatencyInfo(LatencyType::Measured);
    auto& smoothed = GetLatencyInfo(LatencyType::Smoothed);
    measured = {mean, deviation, static_cast<int>(std::ceil(rate * mean))};
    smoothed.time = (mean + incoming) * 0.1f + smoothed.time * 0.9f;
    smoothed.jitter = deviation;
    smoothed.ticks = static_cast<int>(std::ceil(rate * smoothed.time));
}
void ClientServerNetInfo::OnPostNetworkDataReceived(hk::PostNetworkDataReceived&) {
    if (auto* channel = sdk::GetNetChan()) {
        const auto* in = channel->GetIncomingFrame();
        if (in->valid && in->latency != -1) incoming = in->latency;
        const auto* out = channel->GetOutgoingFrame();
        if (out->valid && out->latency != -1) outgoing = out->latency;
    } else {
        incoming = outgoing = 0;
    }
    CalcLatency();
}
}
}
