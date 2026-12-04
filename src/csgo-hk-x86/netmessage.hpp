#pragma once
#include "../aw-core-x86/typedobject.hpp"
#include <string_view>

namespace aw::csgo::sdk {
class NetChan;
class bf_read;
// The engine's protobuf messages own MSVC x86 strings, including their allocator.
struct std_string {
    union { char text[16]; char* heap; };
    unsigned size, capacity;
    std::string_view View() const { return {capacity >= 16 ? heap : text, size}; }
};
extern std_string* (__thiscall *std_string_assign)(std_string*, void*, unsigned);
class NetMessage {
public:
    struct VTable {
        void* slots0to6[7];
        int (__thiscall *getType)(NetMessage*);
    };
    const VTable* vtable;
    int fields4[2];
};
class NetMessageBinder {
public:
    using CreateFromBuffer = NetMessage* (__fastcall *)(NetMessageBinder*, int, bf_read*);
    struct VTable {
        void* slot0;
        int (__thiscall *getType)(NetMessageBinder*);
        void* slot2;
        CreateFromBuffer createFromBuffer;
    };
    const VTable* vtable;
};
struct StringNetMessage : NetMessage {
    std_string* payload;
};
struct SvcUserMessage : StringNetMessage { int id; };

class CLCMsg_Move;
template<class Payload> class NetMessagePB;
template<> class NetMessagePB<CLCMsg_Move> : public NetMessage {
public:
    int backupCommands, newCommands;
    std_string* data;
};
}

namespace aw::csgo::hk {
struct NetChannelCreated : TypedObject<NetChannelCreated, CallbackVars> {
    sdk::NetChan* channel;
};
struct SendDatagram : TypedObject<SendDatagram, CallbackVars> {
    int result;
    sdk::NetChan* channel;
    void* datagram;
};
struct ParseNetMsg : TypedObject<ParseNetMsg, CallbackVars> {
    sdk::NetMessageBinder* binder;
    sdk::bf_read* input;
    sdk::NetMessage* message = nullptr;
    bool callOriginal = true;
};
struct SendNetMsg : TypedObject<SendNetMsg, CallbackVars> {
    sdk::NetMessage* message;
    bool forceReliable, voice, result, send;
};
}
