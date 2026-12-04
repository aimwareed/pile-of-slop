#pragma once
#include "localmove.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace aw::csgo::sdk { class NetChan; class CLCMsg_Move; template<class> class NetMessagePB; }
namespace aw::csgo::hk { struct LevelInit; struct ConnectionStart; struct TickBase; }
namespace aw::csgo::hk { struct PacketStart; struct PacketEnd; struct SendNetMsg; }
namespace aw::csgo::mod {
class ServerState;

struct ServerStateRequest {
    int minimum = -1, maximum = -1;
    int GetMin() const;
    bool IsSet() const;
    void Max(int value);
    void Min(int value);
    void Reset();
};

struct ServerStateRequestData {
    ServerStateRequest processingTicks, shift, burst, choke;
    bool blockCommand = false;
    void Validate();
    void Process(LocalMoveBase&, ServerState*);
};

struct alignas(8) ServerStateCommandMask {
    std::uint64_t processed;
    int count;
    int GetChokedCmds() const;
    int GetProcessedCmds() const;
    bool Contains(unsigned index) const {
        return index < 64 && (processed & (std::uint64_t{1} << index)) != 0;
    }
};

struct ServerStateCommandContext {
    enum : unsigned char { sent = 1, acknowledged = 2, restored = 4 };
    unsigned char flags, newCommands, backupCommands, field3, burstCommands;
    ServerStateCommandMask mask;
    int serverTick, serverTickReceived, tickBase, command;
};

static_assert(sizeof(ServerStateCommandContext) == 40);
static_assert(offsetof(ServerStateCommandContext, mask) == 8);

class ServerState : public Module<ServerState> {
public:
    virtual void ProcessCreateMoveRequests(LocalMoveBase&) = 0;
    virtual void PredictChokedCommands(LocalMoveBase&) = 0;
    virtual ServerStateRequestData* GetRequestData() = 0;
    virtual const ServerStateCommandContext* GetCommandContext(int command) = 0;
    virtual const ServerStateCommandMask& GetCommandMask() = 0;
    virtual int GetClockCorrectionTicks() = 0;
    virtual int GetMaxUserCmdProcessTicks() = 0;
    virtual int GetTicksAllowedForProcessing() = 0;
    virtual int GetTicksAllowedForProcessingServer() = 0;
    virtual int GetCommandsBurstedThisMove() = 0;
    virtual int GetCommandsChokedThisMove() = 0;
    virtual int GetCommandsBlocked() = 0;
    virtual int GetCommandsPredicted() = 0;
    virtual int GetCommandsAcknowledged() = 0;
    virtual int GetCommandsShifted() = 0;
    virtual int GetTickBase() = 0;
    virtual float GetTimeBase() = 0;
    virtual int GetServerTick() = 0;
    virtual int GetTickBaseReceived() = 0;
    virtual int GetServerTickReceived() = 0;
};
extern ServerState* g_serverState;

struct ServerStateEarlyRequest : TypedObject<ServerStateEarlyRequest, CallbackVars> {
    LocalMoveBase move;
    ServerState* server;
};

namespace impl {
struct ServerStateData {
    ServerStateData();

    struct PacketRecord { int command, serverTick, tickBase; };
    ServerStateRequestData requests;
    int ticksAllowed = 0, outgoingTicksAllowed = 0, serverTicksAllowed = 0;
    int maxProcessTicks = 16;
    int acknowledged = 0, lastReplayedCommand = 0, predicted = 0;
    int bursted = 0, choked = 0, blocked = 0, shifted = 0;
    int tickBase = 0, receivedTickBase = 0, outgoingTickBase = 0;
    int serverTick = 0, outgoingServerTick = 0, receivedServerTick = 0;
    int fields104[3]{};
    std::array<PacketRecord, 150> packets{};
    int lastAcknowledgedSequence = 0;
    std::array<ServerStateCommandContext, 150> contexts{};
    ServerStateCommandMask mask{};
    int lastOutgoingCommand = 0, field7940 = 0;
};

static_assert(offsetof(ServerStateData, packets) == 116);
static_assert(offsetof(ServerStateData, contexts) == 1920);
static_assert(offsetof(ServerStateData, mask) == 7920);
static_assert(sizeof(ServerStateData) == 7944);

class ServerState : public mod::ServerState {
public:
    ServerState();
    void ProcessCreateMoveRequests(LocalMoveBase&) override;
    void PredictChokedCommands(LocalMoveBase&) override;
    ServerStateRequestData* GetRequestData() override;
    const ServerStateCommandContext* GetCommandContext(int command) override;
    const ServerStateCommandMask& GetCommandMask() override;
    int GetClockCorrectionTicks() override;
    int GetMaxUserCmdProcessTicks() override;
    int GetTicksAllowedForProcessing() override;
    int GetTicksAllowedForProcessingServer() override;
    int GetCommandsBurstedThisMove() override;
    int GetCommandsChokedThisMove() override;
    int GetCommandsBlocked() override;
    int GetCommandsPredicted() override;
    int GetCommandsAcknowledged() override;
    int GetCommandsShifted() override;
    int GetTickBase() override;
    float GetTimeBase() override;
    int GetServerTick() override;
    int GetTickBaseReceived() override;
    int GetServerTickReceived() override;
protected:
    void PredictCommand(int& allowed, int& tickBase, bool& processed);
    void PredictTickCommand(int& allowed, int& tickBase, bool& processed);
    void PredictPreCommand(int& ticks, int& allowed, int& tickBase, bool& processed);
    void PredictPostCommand(int ticks, int& allowed, int& tickBase, bool& processed);
    void PredictOutgoingCommands(LocalMoveBase&);
    void PreventServerNullSimulation(LocalMoveBase&);
    void ProcessAcknowledgedCommand(int command, int sequence);
    void CorrectPredictedTickBase(int serverTick, int commands, int& tickBase);
    void OnInit(CommonInit&);
    void OnLevelInit(hk::LevelInit&);
    void OnConnectionStart(hk::ConnectionStart&);
    void OnPacketStart(hk::PacketStart&);
    void OnPacketEnd(hk::PacketEnd&);
    void OnCreateCommand(LocalPreMove&);
    void OnFinishCommand(LocalFinishMove&);
    void OnFinishMove(LocalFinishMove&);
    void OnPreMove(LocalPreMove&);
    void OnPreMoveStart(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void OnTickBase(hk::TickBase&);
    void OnSendNetMsg(hk::SendNetMsg&);
    bool OnSendCommands(sdk::NetMessagePB<sdk::CLCMsg_Move>*);
    bool ProcessSendMoveRequests(sdk::NetMessagePB<sdk::CLCMsg_Move>*);

    ServerStateData data;
    std::byte fields7952[12];
    sdk::NetChan* channel;
};
#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(ServerState) == 0x1f20);
#endif
}
}

namespace aw {
template<> csgo::mod::ServerState* ModuleWithFactory<csgo::mod::ServerState>::CreateModule();
}
