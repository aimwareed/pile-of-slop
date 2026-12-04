#pragma once
#include "../aw-core-x86/eulerangles.hpp"
#include "enginetrace.hpp"

namespace aw::csgo::sdk {
class NetMessage;
class ClientMode {
public:
    static void Init();
};
ClientMode* GetClientMode();
class Engine {
public:
    static void Init();
};
Engine* GetEngine();
struct DemoPlaybackParameters {
    std::byte fields0[16];
    bool anonymousPlayerIdentity; // Inferred from the demo playback callbacks.
};
static_assert(offsetof(DemoPlaybackParameters, anonymousPlayerIdentity) == 16);
class DemoPlayer {
public:
    struct VTable {
        void* slots0to18[19];
        DemoPlaybackParameters* (__thiscall *getDemoPlaybackParameters)(DemoPlayer*);
    };
    const VTable* vtable;
};
DemoPlayer* GetDemoPlayer();
class NetChan;
struct PlayerInfo;
struct Achievement {
    struct VTable {
        int (__thiscall *getID)(Achievement*);
        void* slots1to4[4];
        bool (__thiscall *isAchieved)(Achievement*);
    };
    const VTable* vtable;
};
struct AchievementMgr {
    struct VTable {
        Achievement* (__thiscall *getByIndex)(AchievementMgr*, int index, int playerSlot);
        void* slots1to3[3];
        int (__thiscall *getCount)(AchievementMgr*, int playerSlot);
        void* slot5;
        void (__thiscall *award)(AchievementMgr*, int id, int playerSlot);
    };
    const VTable* vtable;
};
class EngineClient {
public:
    struct VTable {
        void* slots0to6[7];
        void (__thiscall *clientCmd)(EngineClient*, const char*);
        bool (__thiscall *getPlayerInfo)(EngineClient*, int, PlayerInfo*);
        int (__thiscall *getPlayerForUserID)(EngineClient*, int);
        void* slots10to11[2];
        int (__thiscall *getLocalPlayer)(EngineClient*);
        void* slots13to17[5];
        void (__thiscall *getViewAngles)(EngineClient*, EulerAngles&);
        void (__thiscall *setViewAngles)(EngineClient*, const EulerAngles&);
        void* slots20to25[6];
        bool (__thiscall *isInGame)(EngineClient*);
        void* slots27to42[16];
        void* (__thiscall *getBSPTreeQuery)(EngineClient*);
        void* slots44to52[9];
        const char* (__thiscall *getLevelName)(EngineClient*);
        void* slots54to58[5];
        void (__thiscall *fireEvents)(EngineClient*);
        void* slots60to77[18];
        NetChan* (__thiscall *getNetChannelInfo)(EngineClient*);
        void* slots79to81[3];
        bool (__thiscall *isPlayingDemo)(EngineClient*);
        void* slots83to91[9];
        bool (__thiscall *isTakingScreenshot)(EngineClient*);
        void* slots93to98[6];
        const char* (__thiscall *getMapEntitiesString)(EngineClient*);
        void* slots100to113[14];
        void (__thiscall *clientCmdUnrestricted)(EngineClient*, const char*, bool);
        void* slots115to120[6];
        AchievementMgr* (__thiscall *getAchievementMgr)(EngineClient*);
        void* slots122to223[102];
        bool (__thiscall *querySlot224)(EngineClient*);
    };
    const VTable* vtable;
    static EngineClient* Get();
    static EngineClient* GetDynamic();
    static EngineClient* s_ptr;
};
struct netframe_header_t {
    std::byte fields0[10];
    bool valid;
    std::byte field11;
    float latency;
};
struct netflow_t {
    std::byte fields0[40];
    netframe_header_t frames[128];
    std::byte fields2088[5636];
};
class NetChan {
public:
    struct VTable {
        void* slot0;
        const char* (__thiscall *getAddress)(NetChan*);
        void* slots2to9[8];
        float (__thiscall *getLatency)(NetChan*, int flow);
        void* slots10to38[29];
        bool (__thiscall *sendNetMsg)(NetChan*, NetMessage*, bool, bool);
    };
    const VTable* vtable;
    std::byte fields4[24];
    int outgoingSequence, incomingSequence;
    int field36, reliableState;
    static void Init();
    static int s_DataFlowOffset, s_PacketDrop;
    static unsigned int m_NetMessages;
    static unsigned int __init_m_NetMessages();
    netflow_t* GetDataFlow(int flow);
    netframe_header_t* GetIncomingFrame();
    netframe_header_t* GetOutgoingFrame();
};
NetChan* GetNetChan();
class CSPlayer;
struct ClientEventInfo {
    unsigned short classId;
    unsigned short field2;
    float fireDelay;
    std::byte fields8[48];
    ClientEventInfo* next;
};
class BaseClientState {
public:
    static void Init();
    static int m_nDeltaTick, lastoutgoingcommand, chokedcommands, last_command_ack;
    int CommandField(int offset) const {
        return *reinterpret_cast<const int*>(reinterpret_cast<const std::byte*>(this) + offset);
    }
    ClientEventInfo* PendingEvents() const {
        return *reinterpret_cast<ClientEventInfo* const*>(reinterpret_cast<const std::byte*>(this) + events);
    }
    std::byte fields0[364];
    int serverTick, clientTick;
private:
    static int oldtickcount, events, hltv;
};
extern BaseClientState* s_clientState;
BaseClientState* GetClientState();
CSPlayer* GetLocalPlayer();
CSPlayer* GetCSPlayer(int index);
bool IsLocalPlayerAlive();
bool IsHostingLan();
extern CSPlayer** s_localplayer;
class CServerConfirmedReservationCheckCallback {
public:
    std::byte fields0[132];
    int field132, field136, field140;
};
extern bool (__stdcall *IsReady)(const char*);
CServerConfirmedReservationCheckCallback* GetServerConfirmedReservationCheck();
}
