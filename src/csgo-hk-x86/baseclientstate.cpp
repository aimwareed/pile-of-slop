#include "replication_events.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <new>

namespace aw::csgo::hk::impl {
class BaseClientState : public hk::BaseClientState {
public:
    BaseClientState();
protected:
    static void __fastcall HkConnectionStart(void*, int, sdk::NetChan*);
    static void __fastcall HkPacketStart(void*, int, int, int);
    static void __fastcall HkPacketEnd(void*, int);
    static void __fastcall HkReadPacketEntities(void*, int, void*);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnConnectionStart(ConnectionStart&);
    void OnPacketStart(PacketStart&);
    void OnPacketEnd(PacketEnd&);
    void OnReadPacketEntities(ReadPacketEntities&);
private:
    std::byte fields8[8]{};
    aw::hk::VTable table;
    decltype(&HkConnectionStart) connectionStart = nullptr;
    decltype(&HkPacketStart) packetStart = nullptr;
    decltype(&HkPacketEnd) packetEnd = nullptr;
    decltype(&HkReadPacketEntities) readPacketEntities = nullptr;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(BaseClientState) == 44);
#endif

BaseClientState::BaseClientState() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    const auto flags = CallbackFlags::Default;
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnHook);
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnUnhook);
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnConnectionStart);
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnPacketStart);
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnPacketEnd);
    system->RegisterCallback(this, 0, flags, &BaseClientState::OnReadPacketEntities);
}

void __fastcall BaseClientState::HkConnectionStart(void*, int, sdk::NetChan* channel) {
    ConnectionStart event;
    event.channel = channel;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall BaseClientState::HkPacketStart(void*, int, int incomingSequence, int outgoingAcknowledged) {
    PacketStart event;
    event.incomingSequence = incomingSequence;
    event.outgoingAcknowledged = outgoingAcknowledged;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall BaseClientState::HkPacketEnd(void*, int) {
    PacketEnd event;
    GetModuleSystem()->RunCallbacks(event);
}

void __fastcall BaseClientState::HkReadPacketEntities(void*, int, void* update) {
    ReadPacketEntities event;
    event.update = static_cast<ReadPacketEntities::Update*>(update);
    GetModuleSystem()->RunCallbacks(event);
}

void BaseClientState::OnConnectionStart(ConnectionStart& event) {
    connectionStart(table.GetInstance(), 0, event.channel);
}

void BaseClientState::OnPacketStart(PacketStart& event) {
    if (event.callOriginal) packetStart(table.GetInstance(), 0, event.incomingSequence, event.outgoingAcknowledged);
}

void BaseClientState::OnPacketEnd(PacketEnd& event) {
    if (event.callOriginal) packetEnd(table.GetInstance(), 0);
}

void BaseClientState::OnReadPacketEntities(ReadPacketEntities& event) {
    readPacketEntities(table.GetInstance(), 0, event.update);
}

void BaseClientState::OnHook(CommonHook&) {
    auto* state = reinterpret_cast<std::byte*>(sdk::GetClientState());
    table.Hook(state + 8);
    auto bind = [&](int slot, auto entry, auto& original) {
        table.HookMethod(slot, reinterpret_cast<void*>(entry), reinterpret_cast<void**>(&original));
    };
    bind(1, &HkConnectionStart, connectionStart);
    bind(5, &HkPacketStart, packetStart);
    bind(6, &HkPacketEnd, packetEnd);
    bind(64, &HkReadPacketEntities, readPacketEntities);
}

void BaseClientState::OnUnhook(CommonUnhook&) {
    table.Unhook();
}
}

namespace aw {
template<> csgo::hk::BaseClientState* ModuleWithFactory<csgo::hk::BaseClientState>::CreateModule() {
    return new (std::nothrow) csgo::hk::impl::BaseClientState();
}
}
