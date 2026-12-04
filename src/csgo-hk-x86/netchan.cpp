#include "netchan.hpp"
#include "replication_events.hpp"
#include "view_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <cstddef>

namespace aw::csgo::hk {
NetChan::NetChan() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnProcessPacket);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnParseNetMsg);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnSendNetMsg);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnSendDatagram);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &NetChan::OnFrameEnd);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &NetChan::OnConnectionStart);
}

sdk::NetMessage* __fastcall NetChan::HkCreateFromBuffer(sdk::NetMessageBinder* binder, int, sdk::bf_read* input) {
    ParseNetMsg event;
    event.binder = binder;
    event.input = input;
    GetModuleSystem()->RunCallbacks(event);
    return event.message;
}

void __fastcall NetChan::HkProcessPacket(sdk::NetChan*, int, void* packet, bool hasHeader) {
    ProcessPacket event;
    event.packet = packet;
    event.hasHeader = hasHeader;
    GetModuleSystem()->RunCallbacks(event);
}

void NetChan::OnParseNetMsg(ParseNetMsg& event) {
    if (!event.callOriginal) return;
    auto* binder = event.binder;
    const int type = binder->vtable->getType(binder);
    auto* original = reinterpret_cast<const sdk::NetMessageBinder::VTable*>(binders[type].GetOriginalTable());
    event.message = original->createFromBuffer(binder, 0, event.input);
}

void NetChan::OnProcessPacket(ProcessPacket& event) {
    processPacket(static_cast<sdk::NetChan*>(channel.GetInstance()), 0, event.packet, event.hasHeader);
}

bool __fastcall NetChan::HkSendNetMsg(sdk::NetChan*, int, sdk::NetMessage* message, bool forceReliable, bool voice) {
    SendNetMsg event;
    event.message = message;
    event.forceReliable = forceReliable;
    event.voice = voice;
    event.result = true;
    event.send = true;
    GetModuleSystem()->RunCallbacks(event);
    return event.result;
}

void NetChan::OnSendNetMsg(SendNetMsg& event) {
    if (event.send)
        event.result = sendNetMsg(static_cast<sdk::NetChan*>(channel.GetInstance()), 0,
                                  event.message, event.forceReliable, event.voice);
}

void NetChan::OnSendDatagram(SendDatagram& event) {
    event.result = sendDatagram(static_cast<sdk::NetChan*>(channel.GetInstance()), 0, event.datagram);
}

void NetChan::HookNetChan(sdk::NetChan* netChannel) {
    channel.Hook(netChannel);
    channel.HookMethod(39, reinterpret_cast<void*>(&HkProcessPacket),
                       reinterpret_cast<void**>(&processPacket));
    channel.HookMethod(40, reinterpret_cast<void*>(&HkSendNetMsg),
                       reinterpret_cast<void**>(&sendNetMsg));
    channel.HookMethod(46, reinterpret_cast<void*>(&HkSendDatagram),
                       reinterpret_cast<void**>(&sendDatagram));

    struct MessageSlot {
        sdk::NetMessageBinder** binders;
        unsigned int fields4[2];
        int binderCount;
        unsigned int field16;
    };
    static_assert(sizeof(MessageSlot) == 20);
    static_assert(offsetof(MessageSlot, binderCount) == 12);

    auto* messageList = reinterpret_cast<char*>(netChannel) + sdk::NetChan::m_NetMessages;
    auto* slot = *reinterpret_cast<MessageSlot**>(messageList);
    auto* slotEnd = slot + *reinterpret_cast<int*>(
        messageList + offsetof(MessageSlot, binderCount));
    for (; slot != slotEnd; ++slot) {
        if (slot->binderCount <= 0) continue;
        auto* binder = *slot->binders;
        const unsigned int type = binder->vtable->getType(binder);
        if (type >= binders.size()) binders.resize(type + 1);
        binders[type].Hook(binder);
        binders[type].HookMethod(3, reinterpret_cast<void*>(&HkCreateFromBuffer), nullptr);
    }
}

void NetChan::Rehook(bool force) {
    auto* netChannel = sdk::GetNetChan();
    if (!netChannel) return;
    if (reinterpret_cast<void*>(netChannel->vtable->sendNetMsg) ==
            reinterpret_cast<void*>(&HkSendNetMsg) &&
        !force)
        return;

    channel.Unhook(true);
    for (auto& binder : binders) binder.Unhook(true);
    HookNetChan(netChannel);
    NetChannelCreated created;
    created.channel = netChannel;
    GetModuleSystem()->RunCallbacks(created);
}

int __fastcall NetChan::HkSendDatagram(sdk::NetChan* channel, int, void* datagram) {
    const int sequence = channel->outgoingSequence;
    const int reliableState = channel->reliableState;
    SendDatagram event;
    event.result = 0;
    event.channel = channel;
    event.datagram = datagram;
    GetModuleSystem()->RunCallbacks(event);
    channel->outgoingSequence = sequence;
    channel->reliableState = reliableState;
    return event.result;
}

void NetChan::OnConnectionStart(ConnectionStart&) {
    Rehook(true);
}

void NetChan::OnFrameEnd(FrameEnd&) {
    Rehook(false);
}

// The original startup callback consists of a single ret 4.
void NetChan::OnHook(CommonHook&) {}

void NetChan::OnUnhook(CommonUnhook&) {
    channel.Unhook();
    for (auto& binder : binders) binder.Unhook();
}
}
