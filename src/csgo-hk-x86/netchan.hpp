#pragma once
#include "netmessage.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-hk-x86/vtable.hpp"
#include <vector>

namespace aw::csgo::hk {
struct ProcessPacket;
struct ConnectionStart;
struct FrameEnd;

class NetChan : public Module<NetChan> {
public:
    NetChan();
    void Rehook(bool);
protected:
    static sdk::NetMessage* __fastcall HkCreateFromBuffer(sdk::NetMessageBinder*, int, sdk::bf_read*);
    static void __fastcall HkProcessPacket(sdk::NetChan*, int, void*, bool);
    static int __fastcall HkSendDatagram(sdk::NetChan*, int, void*);
    static bool __fastcall HkSendNetMsg(sdk::NetChan*, int, sdk::NetMessage*, bool, bool);
    void OnHook(CommonHook&);
    void OnUnhook(CommonUnhook&);
    void OnProcessPacket(ProcessPacket&);
    void OnParseNetMsg(ParseNetMsg&);
    void OnSendNetMsg(SendNetMsg&);
    void OnSendDatagram(SendDatagram&);
    void OnFrameEnd(FrameEnd&);
    void OnConnectionStart(ConnectionStart&);
    void HookNetChan(sdk::NetChan*);
private:
    aw::hk::VTable channel;
    std::vector<aw::hk::VTable> binders;
    decltype(&HkProcessPacket) processPacket = nullptr;
    decltype(&HkSendNetMsg) sendNetMsg = nullptr;
    decltype(&HkSendDatagram) sendDatagram = nullptr;
};
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(NetChan) == 44 && sizeof(ParseNetMsg) == 20);
#endif
}
