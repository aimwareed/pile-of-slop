#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include <array>

namespace aw::csgo::hk { struct NetChannelCreated; struct SendDatagram; struct SuppressLists_NetUpdateEnd; }
namespace aw::csgo::mod {
class FakeLatency : public Module<FakeLatency> {};

namespace impl {
class FakeLatency : public mod::FakeLatency {
public:
    FakeLatency();
protected:
    void OnNetChannelCreated(hk::NetChannelCreated&);
    void OnNetUpdateEnd(hk::SuppressLists_NetUpdateEnd&);
    void OnSendDatagram(hk::SendDatagram&);
private:
    struct Sample {
        float realtime;
        int sequence;
        int reliableState;
    };
    int field8 = 0;
    int lastSequence = 0;
    std::array<Sample, 128> samples{};
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(FakeLatency) == 0x610);
#endif
}
}
namespace aw {
template<> csgo::mod::FakeLatency* ModuleWithFactory<csgo::mod::FakeLatency>::CreateModule();
}
