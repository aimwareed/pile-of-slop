#include "serverstate.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <algorithm>

namespace aw::csgo::mod::impl {

void ServerState::PredictCommand(int& allowed, int& tickBase, bool& processed) {
    if (allowed > 0) {
        --allowed;
        ++tickBase;
        processed = true;
    }
}

void ServerState::PredictTickCommand(int& allowed, int& tickBase, bool& processed) {
    if (data.maxProcessTicks && allowed > data.maxProcessTicks) {
        PredictCommand(allowed, tickBase, processed);
        allowed = std::min(allowed, data.maxProcessTicks);
    }
}

void ServerState::PredictPreCommand(int& ticks, int& allowed, int& tickBase, bool& processed) {
    ticks = std::clamp(ticks, 0, 64);
    while (ticks > 1) {
        ++allowed;
        PredictTickCommand(allowed, tickBase, processed);
        --ticks;
    }
    allowed += ticks;
}

void ServerState::PredictPostCommand(int ticks, int& allowed, int& tickBase, bool& processed) {
    if (ticks > 0) PredictTickCommand(allowed, tickBase, processed);
}

void ServerState::CorrectPredictedTickBase(int serverTick, int commands, int& tickBase) {
    if (commands <= 0) return;
    const int correction = GetClockCorrectionTicks();
    const int target = serverTick + correction;
    const int endTick = tickBase + commands;
    if (endTick < serverTick || endTick > target + correction)
        tickBase = target - commands + 1;
}

void ServerState::PredictOutgoingCommands(LocalMoveBase&) {
    int& allowed = data.outgoingTicksAllowed;
    int& tickBase = data.outgoingTickBase;
    allowed = data.serverTicksAllowed;
    tickBase = data.receivedTickBase;
    data.outgoingServerTick = data.receivedServerTick;

    const int oldest = data.predicted - static_cast<int>(data.contexts.size());
    data.lastOutgoingCommand = std::clamp(data.lastOutgoingCommand, oldest, data.predicted - 1);
    data.acknowledged = std::clamp(data.acknowledged, oldest, data.lastOutgoingCommand);
    data.lastReplayedCommand = data.acknowledged;
    for (int n = data.acknowledged + 1; n <= data.lastOutgoingCommand; ++n) {
        const auto& context = data.contexts[static_cast<unsigned>(n) % data.contexts.size()];
        if (context.command != n || !(context.flags & context.sent)) continue;

        int ticks = std::max(1, context.newCommands - context.burstCommands - context.field3);
        data.outgoingServerTick += ticks;
        bool processed = false;
        PredictPreCommand(ticks, allowed, tickBase, processed);
        CorrectPredictedTickBase(data.outgoingServerTick, std::min<int>(context.newCommands, allowed), tickBase);
        for (int i = 0; i < context.newCommands; ++i) {
            if (context.mask.Contains(i)) PredictCommand(allowed, tickBase, processed);
        }
        PredictPostCommand(ticks, allowed, tickBase, processed);
        data.lastReplayedCommand = n;
    }
}

void ServerState::PredictChokedCommands(LocalMoveBase&) {
    int& allowed = data.ticksAllowed;
    int& tickBase = data.tickBase;
    allowed = data.outgoingTicksAllowed;
    tickBase = data.outgoingTickBase;
    data.serverTick = data.outgoingServerTick;
    data.requests.Validate();

    int choked = data.choked;
    const int requested = GetRequestData()->choke.GetMin();
    if (requested != -1) choked = std::max(choked, requested);
    int commands = choked + 1;
    data.serverTick += commands;
    int ticks = commands;
    bool processed = false;
    PredictPreCommand(ticks, allowed, tickBase, processed);
    const int burst = GetRequestData()->burst.GetMin();
    if (burst != -1) commands += burst;
    const int shift = GetRequestData()->shift.GetMin();
    if (shift != -1) commands += shift;
    CorrectPredictedTickBase(data.serverTick, std::min(allowed, commands), tickBase);
    for (int i = 0; i < data.mask.count; ++i) {
        if (data.mask.Contains(i)) PredictCommand(allowed, tickBase, processed);
    }
}

void ServerState::OnFinishMove(LocalFinishMove& move) {
    const bool burst = move.burstMove;
    if (burst) ++data.bursted;
    else ++data.choked;
    if (move.restorePreMove) ++data.blocked;
    else data.blocked = 0;
    if (static_cast<unsigned>(data.mask.count) < 64) {
        if (!move.restorePreMove) data.mask.processed |= std::uint64_t{1} << data.mask.count;
        ++data.mask.count;
    }
    bool processed = false;
    if (!move.restorePreMove) PredictCommand(data.ticksAllowed, data.tickBase, processed);
    if (!burst) PredictPostCommand(1, data.ticksAllowed, data.tickBase, processed);
    if (GetRequestData()->shift.GetMin() > 0 && data.ticksAllowed > 0) ++data.shifted;
    else data.shifted = 0;
    if (burst) GetRequestData();
    OnFinishCommand(move);
}

void ServerState::PreventServerNullSimulation(LocalMoveBase& move) {
    if (data.maxProcessTicks != 0) {
        if (!move.sendPacket && data.bursted + data.choked + 1 > data.maxProcessTicks) {
            move.sendPacket = true;
            move.burstMove = false;
        }
        if (data.ticksAllowed > data.maxProcessTicks + 1) {
            if (!move.burstMove) move.sendPacket = true;
            if (data.mask.GetProcessedCmds() == 0) move.restorePreMove = false;
        }
    }
    if (move.sendPacket) move.burstMove = false;
}

void ServerState::ProcessCreateMoveRequests(LocalMoveBase& move) {
    data.requests.Validate();
    data.requests.Process(move, this);
    PreventServerNullSimulation(move);
    PredictChokedCommands(move);
}

void ServerState::ProcessAcknowledgedCommand(int command, int sequence) {
    const int history = static_cast<int>(data.packets.size()) - 1;
    const int oldestCommand = std::max(data.acknowledged, data.predicted - history);
    const int first = std::max(data.lastAcknowledgedSequence, sequence - history);
    data.acknowledged = command;
    data.lastAcknowledgedSequence = sequence;
    const auto packetAt = [&](int n) -> const ServerStateData::PacketRecord& {
        return data.packets[static_cast<unsigned>(n) % data.packets.size()];
    };
    const auto* previous = &packetAt(first);
    if (!previous->serverTick || !previous->command) return;

    int& allowed = data.serverTicksAllowed;
    int tickBase = previous->tickBase;
    int serverTick = previous->serverTick;
    int lastCommand = previous->command;
    const auto* initial = GetCommandContext(lastCommand);
    bool processed = !initial || initial->mask.Contains(initial->mask.GetChokedCmds());

    for (int n = first + 1; n <= sequence; ++n) {
        const auto& packet = packetAt(n);
        const auto* context = GetCommandContext(packet.command);
        if (!context) break;
        int ticks = packet.serverTick - previous->serverTick;
        PredictPreCommand(ticks, allowed, tickBase, processed);
        serverTick += ticks;
        if ((context->flags & context->sent) && (context->flags & context->acknowledged)
            && context->command != lastCommand) {
            int dropped = 0;
            for (int j = packet.command - 1; j > previous->command; --j) {
                const auto* past = GetCommandContext(j);
                if (!past || !(past->flags & past->sent) || (past->flags & past->acknowledged)) break;
                dropped += past->newCommands;
            }
            dropped = std::min(dropped, sdk::sv_max_dropped_packets_to_process->SilentGetInt());
            CorrectPredictedTickBase(serverTick, std::min(allowed, dropped + context->newCommands), tickBase);

            int next = packet.command - context->mask.GetChokedCmds() - dropped;
            int backups = dropped;
            if (dropped > context->backupCommands) {
                backups = context->backupCommands;
                for (int i = dropped - backups; i > 0; --i) {
                    if (processed) PredictCommand(allowed, tickBase, processed);
                    ++next;
                }
            }
            int start = next;
            for (int j = packet.command - 1; j > oldestCommand; --j) {
                const auto* past = GetCommandContext(j);
                if (!past || !(past->flags & past->sent) || (past->flags & past->acknowledged)) break;
                if (j <= next) {
                    start = j;
                    break;
                }
            }
            for (int i = 0; i < backups; ++i, ++next) {
                const auto* past = GetCommandContext(start);
                if (!past) break;
                if (next >= start + past->mask.count) {
                    while (++start < packet.command) {
                        past = GetCommandContext(start);
                        if (!past || (past->flags & past->sent)) break;
                    }
                    if (!past) break;
                }
                if (past->mask.Contains(next - start)) PredictCommand(allowed, tickBase, processed);
            }
            for (int i = 0; i < context->newCommands; ++i) {
                if (context->mask.Contains(i)) PredictCommand(allowed, tickBase, processed);
                else processed = false;
            }
        }
        PredictPostCommand(ticks, allowed, tickBase, processed);
        previous = &packet;
        lastCommand = context->command;
    }
}

} // namespace aw::csgo::mod::impl
