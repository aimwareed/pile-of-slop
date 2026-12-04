#include "serverstate.hpp"
#include "cheatsecurity.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-hk-x86/clientmode.hpp"
#include "../csgo-hk-x86/netmessage.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/bitbuf.hpp"
#include "../csgo-sdk-x86/classhelper.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/usercmd.hpp"
#include "../csgo-sdk-x86/view.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>
#include <bit>
#include <cstring>
#include <limits>
#include <new>

namespace aw::csgo::sdk {
const int MAX_BACKUP_COMMANDS = 7;
}

namespace aw {
template<> csgo::mod::ServerState* ModuleWithFactory<csgo::mod::ServerState>::CreateModule() {
    using State = csgo::mod::impl::ServerState;
    void* storage = ::operator new(sizeof(State), std::nothrow);
    if (!storage) return nullptr;
    std::memset(storage, 0, sizeof(State));
    return new (storage) State();
}
}

namespace aw::csgo::mod {
ServerState* g_serverState;

int ServerStateRequest::GetMin() const {
    return maximum == -1 ? minimum : std::min(minimum, maximum);
}

bool ServerStateRequest::IsSet() const {
    return minimum != -1 || maximum != -1;
}

void ServerStateRequest::Max(int value) {
    maximum = maximum == -1 ? value : std::min(maximum, value);
}

void ServerStateRequest::Min(int value) {
    minimum = minimum == -1 ? value : std::max(minimum, value);
}

void ServerStateRequest::Reset() {
    minimum = maximum = -1;
}

void ServerStateRequestData::Validate() {
    if (burst.GetMin() != -1) {
        processingTicks.Reset();
        choke.Reset();
    } else if (processingTicks.GetMin() != -1) {
        choke.Reset();
    }
}

void ServerStateRequestData::Process(LocalMoveBase& move, ServerState* server) {
    const int burstCount = server->GetCommandsBurstedThisMove() + 1;
    const int choked = server->GetCommandsChokedThisMove();
    const int allowed = server->GetTicksAllowedForProcessing();
    const int limit = server->GetMaxUserCmdProcessTicks();
    const int queued = choked + burstCount;

    if (choke.maximum != -1 && choked >= choke.maximum) {
        move.sendPacket = true;
    } else if (choke.GetMin() != -1 && queued <= choke.GetMin()) {
        move.sendPacket = queued > limit;
        if (!move.sendPacket && allowed > limit + 1) move.burstMove = true;
    }

    if (burst.maximum != -1 && burstCount > burst.maximum) {
        move.burstMove = false;
    } else if (burst.GetMin() != -1 && burstCount < burst.GetMin()) {
        move.sendPacket = false;
        move.burstMove = true;
    }

    if (processingTicks.maximum != -1 && allowed > processingTicks.maximum) {
        move.sendPacket = false;
        move.burstMove = true;
    } else if (processingTicks.GetMin() != -1 && allowed < processingTicks.GetMin()) {
        move.restorePreMove = true;
        move.sendPacket = true;
    } else {
        processingTicks.Reset();
    }
    if (blockCommand) move.restorePreMove = true;
}

int ServerStateCommandMask::GetChokedCmds() const {
    return count > 0 ? count - 1 : 0;
}

int ServerStateCommandMask::GetProcessedCmds() const {
    if (count <= 0) return 0;
    if (count >= 64) return std::popcount(processed);
    return std::popcount(processed & ((std::uint64_t{1} << count) - 1));
}

namespace impl {
ServerStateData::ServerStateData() = default;

ServerState::ServerState() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    constexpr int first = std::numeric_limits<int>::min();
    constexpr int last = std::numeric_limits<int>::max();
    auto listen = [&](int priority, auto callback) {
        system->RegisterCallback(this, priority, CallbackFlags::Default, callback);
    };
    listen(0, &ServerState::OnInit);
    listen(first, &ServerState::OnPreMoveStart);
    listen(first + 10, &ServerState::OnPreMove);
    listen(last, &ServerState::OnPostMove);
    listen(last, &ServerState::OnFinishMove);
    listen(first, &ServerState::OnSendNetMsg);
    listen(first, &ServerState::OnPacketStart);
    listen(first, &ServerState::OnPacketEnd);
    listen(-1, &ServerState::OnTickBase);
    listen(0, &ServerState::OnLevelInit);
    listen(0, &ServerState::OnConnectionStart);
    channel = nullptr;
}

ServerStateRequestData* ServerState::GetRequestData() { return &data.requests; }
const ServerStateCommandMask& ServerState::GetCommandMask() { return data.mask; }

const ServerStateCommandContext* ServerState::GetCommandContext(int command) {
    const auto& context = data.contexts[static_cast<unsigned>(command) % data.contexts.size()];
    return context.command == command ? &context : nullptr;
}

int ServerState::GetClockCorrectionTicks() {
    float seconds = sdk::sv_clockcorrection_msecs->SilentGetFloat() * 0.001f;
    seconds = std::min(1.0f, std::max(seconds, 0.0f));
    return static_cast<int>(seconds / sdk::GlobalVars::Client().interval_per_tick + 0.5f);
}

int ServerState::GetMaxUserCmdProcessTicks() { return data.maxProcessTicks; }
int ServerState::GetTicksAllowedForProcessing() { return data.ticksAllowed; }
int ServerState::GetTicksAllowedForProcessingServer() { return data.serverTicksAllowed; }
int ServerState::GetCommandsBurstedThisMove() { return data.bursted; }
int ServerState::GetCommandsChokedThisMove() { return data.choked; }
int ServerState::GetCommandsBlocked() { return data.blocked; }
int ServerState::GetCommandsPredicted() { return data.predicted; }
int ServerState::GetCommandsAcknowledged() { return data.acknowledged; }
int ServerState::GetCommandsShifted() { return data.shifted; }
int ServerState::GetTickBase() { return data.tickBase; }
int ServerState::GetTickBaseReceived() { return data.receivedTickBase; }
int ServerState::GetServerTick() { return data.serverTick; }
int ServerState::GetServerTickReceived() { return data.receivedServerTick; }

float ServerState::GetTimeBase() {
    return data.tickBase * sdk::GlobalVars::Client().interval_per_tick;
}

void ServerState::OnInit(CommonInit&) {
    channel = sdk::GetNetChan();
}

void ServerState::OnLevelInit(hk::LevelInit&) {
    data = ServerStateData{};
}

void ServerState::OnConnectionStart(hk::ConnectionStart&) {
    data = ServerStateData{};
}

void ServerState::OnCreateCommand(LocalPreMove& move) {
    auto& context = data.contexts[static_cast<unsigned>(data.predicted) % data.contexts.size()];
    context.flags = context.backupCommands = context.newCommands = 0;
    context.field3 = context.burstCommands = 0;
    context.mask = {};
    context.command = move.commandNumber;
}

void ServerState::OnFinishCommand(LocalFinishMove& move) {
    auto& context = data.contexts[static_cast<unsigned>(data.predicted) % data.contexts.size()];
    context.serverTick = data.serverTick;
    context.serverTickReceived = data.receivedServerTick;
    context.tickBase = data.tickBase;
    context.flags = (context.flags & ~4u) | (move.restorePreMove ? 4u : 0u);
}

void ServerState::OnPreMove(LocalPreMove& move) {
    ServerStateEarlyRequest request;
    request.move = move;
    request.server = this;
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(request);
    ProcessCreateMoveRequests(move);
    OnCreateCommand(move);
}

void ServerState::OnPreMoveStart(LocalPreMove& move) {
    channel = sdk::GetNetChan();
    data.maxProcessTicks = static_cast<int>(g_menuMiscEnhancement->maxProcessTicks->GetValue());
    if (g_cheatSecurity->IsValveDS()) data.maxProcessTicks = 7;
    data.predicted = move.commandNumber;
    PredictOutgoingCommands(move);
    PredictChokedCommands(move);
}

void ServerState::OnTickBase(hk::TickBase& event) {
    auto* player = sdk::GetLocalPlayer();
    if (player && player->IsAlive() && player == event.player)
        data.receivedTickBase = event.data->intValue;
}

void ServerState::OnPostMove(LocalPostMove& move) {
    ProcessCreateMoveRequests(move);
}

void ServerState::OnSendNetMsg(hk::SendNetMsg& event) {
    if (event.message->vtable->getType(event.message) == 9 &&
        !OnSendCommands(static_cast<sdk::NetMessagePB<sdk::CLCMsg_Move>*>(event.message))) {
        event.send = false;
    }
}

bool ServerState::OnSendCommands(sdk::NetMessagePB<sdk::CLCMsg_Move>* message) {
    if (!ProcessSendMoveRequests(message)) return false;
    auto& context = data.contexts[static_cast<unsigned>(data.predicted) % data.contexts.size()];
    const auto total = static_cast<unsigned>(message->backupCommands) + message->newCommands;
    if (context.command != data.predicted || static_cast<int>(total) <= 0) return true;

    context.flags |= ServerStateCommandContext::sent;
    context.newCommands = static_cast<unsigned char>(message->newCommands);
    context.backupCommands = static_cast<unsigned char>(message->backupCommands);
    context.field3 = static_cast<unsigned char>(data.field7940);
    context.burstCommands = static_cast<unsigned char>(data.bursted);
    context.mask = data.mask;

    data.lastOutgoingCommand = data.predicted;
    data.mask.processed = 0;
    data.mask.count = 0;
    data.field7940 = 0;
    data.bursted = data.choked = 0;
    data.requests.choke.Reset();
    data.requests.burst.Reset();
    data.requests.blockCommand = false;
    data.requests.shift.Reset();
    return true;
}

bool ServerState::ProcessSendMoveRequests(sdk::NetMessagePB<sdk::CLCMsg_Move>* message) {
    const bool valveDS = g_cheatSecurity->IsValveDS();
    const bool antiSmac = g_cheatSecurity->IsAntiSMAC();
    auto& requests = data.requests;

    int shift = requests.shift.minimum;
    if (requests.shift.maximum != -1 && shift > requests.shift.maximum)
        shift = requests.shift.maximum;
    shift = std::max(shift, 0);
    if (shift == 1000)
        shift = data.maxProcessTicks;
    else if (shift > data.ticksAllowed)
        shift = data.ticksAllowed;
    if (antiSmac) shift = 0;

    std::array<unsigned char, 4000> storage{};
    sdk::bf_write buffer;
    buffer.StartWriting(storage.data(), static_cast<int>(storage.size()), 0, -1);

    auto* state = sdk::GetClientState();
    const int lastCommand = state->CommandField(sdk::BaseClientState::lastoutgoingcommand) +
                            state->CommandField(sdk::BaseClientState::chokedcommands) + 1;
    const int chokedPlusOne = state->CommandField(sdk::BaseClientState::chokedcommands) + 1;
    const int maxCommands = valveDS || antiSmac ? 15 : 62;
    int backupCommands = std::min(maxCommands, chokedPlusOne);
    int newCommands = std::min(2, std::max(maxCommands - backupCommands - shift, 0));

    if (!valveDS && !antiSmac) {
        const int future = sdk::sv_max_usercmd_future_ticks->SilentGetInt();
        const int available = std::max(lastCommand - data.acknowledged - 1, 2);
        newCommands = std::min(std::min(future, available),
                               std::max(maxCommands - backupCommands - shift, 0));
    }

    int previousCommand = -1;
    int writtenCommand = -1;
    bool success = true;
    const int firstCommand = lastCommand - backupCommands - newCommands + 1;
    auto* commands = *reinterpret_cast<sdk::UserCmd**>(
        reinterpret_cast<char*>(sdk::Input::s_input) + sdk::Input::m_pCommands);
    auto* client = sdk::HLClient::Get();
    for (int command = firstCommand; command <= lastCommand; ++command) {
        auto* current = &commands[static_cast<unsigned int>(command) % 150];
        if (!current) continue;
        g_cheatSecurity->ValidateUserCmd(current);
        const bool isNew = command >= lastCommand - backupCommands + 1;
        success = success && client->vtable->writeUsercmdDeltaToBuffer(
                                 client, 0, &buffer, previousCommand, command, isNew);
        previousCommand = command;
        writtenCommand = command;
    }
    if (!success) return false;

    if (shift > 0 && writtenCommand >= 0) {
        auto base = commands[static_cast<unsigned int>(writtenCommand) % 150];
        int count = backupCommands;
        for (int i = 0; i < shift && count < maxCommands; ++i) {
            auto copy = base;
            copy.tickCount = g_cheatSecurity->GetFreezeTickCount(copy.tickCount);
            sdk::WriteUsercmdWrapper(&buffer, &base, &copy);
            ++data.predicted;
            ++data.field7940;
            if (data.mask.count < 64) ++data.mask.count;
            ++count;
        }
        backupCommands = count;
    }

    message->newCommands = backupCommands;
    message->backupCommands = newCommands;
    const int bytes = buffer.GetNumBytesWritten();
    sdk::std_string_assign(message->data, buffer.data, static_cast<unsigned int>(bytes));
    return true;
}

void ServerState::OnPacketStart(hk::PacketStart& event) {
    const auto* context = GetCommandContext(event.outgoingAcknowledged);
    if (context && !(context->flags & context->sent))
        event.outgoingAcknowledged = std::min(event.outgoingAcknowledged, data.acknowledged);
}

void ServerState::OnPacketEnd(hk::PacketEnd&) {
    channel = sdk::GetNetChan();
    const int sequence = channel->outgoingSequence;
    const int command = channel->incomingSequence;
    const int tick = sdk::GetClientState()->serverTick;
    data.packets[static_cast<unsigned>(sequence) % data.packets.size()] = {command, tick, data.receivedTickBase};

    auto& context = data.contexts[static_cast<unsigned>(command) % data.contexts.size()];
    if (context.command != command || (context.flags & context.acknowledged)) return;
    context.flags |= context.acknowledged;
    data.receivedServerTick = tick;
    ProcessAcknowledgedCommand(command, sequence);
    if (context.mask.count > data.maxProcessTicks && context.mask.GetProcessedCmds() <= 4) {
        const int allowed = data.receivedServerTick + ServerState::GetClockCorrectionTicks() - data.receivedTickBase;
        data.serverTicksAllowed = std::min(std::max(allowed, 0), data.maxProcessTicks);
    }
}
}
}
