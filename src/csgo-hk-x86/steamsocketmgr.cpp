#include "steamsocketmgr.hpp"
#include <new>

namespace aw::csgo::hk::impl {
class SteamSocketMgr : public hk::SteamSocketMgr {
public:
    SteamSocketMgr();
protected:
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnNetSendTo(NetSendTo&);
    void OnNetRecvFrom(NetRecvFrom&);
private:
    using Word = std::uint32_t;
    using SocketCall = int (__fastcall *)(void*, int, Word, Word, Word, Word, Word);
    Word field8{};
    void* instance{};
    Word fields16[2]{};
    SocketCall sendTo{};
    SocketCall recvFrom{};
};
static_assert(sizeof(void*) != 4 || sizeof(SteamSocketMgr) == 0x20);

SteamSocketMgr::SteamSocketMgr() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamSocketMgr::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamSocketMgr::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamSocketMgr::OnNetSendTo);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &SteamSocketMgr::OnNetRecvFrom);
}

void SteamSocketMgr::OnHook(CommonHook&) {}
void SteamSocketMgr::OnUnhook(CommonUnhook&) {}

void SteamSocketMgr::OnNetSendTo(NetSendTo& event) {
    const auto& a = event.arguments;
    if (event.callOriginal)
        event.result = sendTo(instance, 0, a[0], a[1], a[2], a[3], a[4]);
}

void SteamSocketMgr::OnNetRecvFrom(NetRecvFrom& event) {
    const auto& a = event.arguments;
    if (event.callOriginal)
        event.result = recvFrom(instance, 0, a[0], a[1], a[2], a[3], a[4]);
}
}

namespace aw {
template<> csgo::hk::SteamSocketMgr* ModuleWithFactory<csgo::hk::SteamSocketMgr>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::SteamSocketMgr();
}
}
