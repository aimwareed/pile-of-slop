#include "predictionstate.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include <algorithm>
#include <cstdlib>

namespace aw::csgo::mod { PredictionState* g_predictionState; }

namespace aw::csgo::mod::impl {
PredictableLocalData::PredictableLocalData() = default;
PredictableLocalData::~PredictableLocalData() = default;

void PredictionState::FindDescMapPredictables(sdk::BaseEntity* entity, StaticVector<sdk::BaseEntity*, 16>& result) {
    FindDescMapPredictablesR(entity, entity, entity->vtable->getPredDescMap(entity), result);
}
void PredictionState::FindDescMapPredictablesR(sdk::BaseEntity* root, sdk::BaseEntity* entity, sdk::datamap_t* map,
                                              StaticVector<sdk::BaseEntity*, 16>& result) {
    if (result.count == result.values.size() || std::find(result.begin(), result.end(), entity) != result.end()) return;
    auto* ancestor = entity;
    while (ancestor && ancestor != root) {
        auto* parent = ancestor->Property<sdk::BaseHandle>(sdk::BaseEntity::__prop_GetMoveParent).Get();
        if (parent == ancestor) return;
        ancestor = parent;
    }
    if (!ancestor || !map || !map->optimized) return;
    result.values[result.count++] = entity;
    for (; map; map = map->baseMap) {
        for (int i = 0; i < map->count; ++i) {
            const auto& field = map->fields[i];
            if (field.type == 10) {
                FindDescMapPredictablesR(root, entity, field.embedded, result);
            } else if (field.type == 13 && field.offset && field.byteSize) {
                auto* handles = &entity->Property<sdk::BaseHandle>(field.offset);
                for (unsigned int j = 0; j < field.elementCount; ++j) {
                    if (auto* child = handles[j].Get())
                        FindDescMapPredictablesR(root, child, child->vtable->getPredDescMap(child), result);
                }
            }
        }
    }
}

void PredictionState::ResetPredictableList() {
    savedCommands[0] = savedCommands[1] = 0;
    predictables.clear();
}
void PredictionState::OnConnectionStart(hk::ConnectionStart&) { ResetPredictableList(); }
void PredictionState::OnLevelInit(hk::LevelInit&) { ResetPredictableList(); }

void PredictionState::UpdatePredictableList(LocalMoveBase& move) {
    StaticVector<sdk::BaseEntity*, 16> current;
    FindDescMapPredictables(move.player, current);
    std::erase_if(predictables, [&](const auto& pair) {
        return std::find(current.begin(), current.end(), pair.first) == current.end();
    });
    for (auto* entity : current) {
        auto [it, inserted] = predictables.try_emplace(entity);
        if (inserted) {
            auto& data = it->second;
            data.preMove.TransferData(entity, PredictionCopy::Save);
            data.postMove = data.preMove;
        }
    }
}

int PredictionState::GetPredictablesMemoryUsage() {
    std::size_t bytes = 0;
    for (const auto& [entity, data] : predictables) {
        bytes += data.preMove.Size() + data.postMove.Size();
        for (const auto& entry : data.history.entries) bytes += entry.snapshot.Size();
    }
    return static_cast<int>(bytes);
}

const std::vector<EnemyAttackInfo>& PredictionState::GetPotentialEnemyAttacks() { return attacks; }

void PredictionState::BackupToCommandHistory(int command) {
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    StaticVector<sdk::BaseEntity*, 16> current;
    FindDescMapPredictables(local, current);
    for (auto* entity : current) {
        auto it = predictables.find(entity);
        if (it == predictables.end()) continue;
        auto& entry = it->second.history[command];
        const int tick = sdk::GetClientState()->serverTick;
        if (entry.command == command && entry.serverTick == tick) continue;
        entry.snapshot.TransferData(entity, PredictionCopy::Save);
        entry.command = command;
        entry.serverTick = tick;
    }
}

void PredictionState::InvalidatePredictablesPhysics(LocalMoveBase& move) {
    UpdatePredictableList(move);
    for (const auto& [entity, data] : predictables) {
        entity->Property<int>(sdk::BaseEntity::__prop_GetEFlags) |= 0x1800;
        Vector3 velocity;
        entity->EstimateAbsVelocity(velocity);
    }
}

void PredictionState::TransferPredictableData(LocalMoveBase& move, int mode, PredictableMoveSlot slot) {
    auto& command = savedCommands[static_cast<int>(slot)];
    bool restoring = (mode & (PredictionCopy::Restore | PredictionCopy::CompareNetworked)) != 0;
    if (restoring && (!command || std::abs(static_cast<long long>(move.commandNumber) - command) > 64)) {
        restoring = false;
        mode = PredictionCopy::Save;
    }
    UpdatePredictableList(move);
    InvalidatePredictablesPhysics(move);
    for (auto& [entity, data] : predictables) {
        auto& snapshot = slot == PredictableMoveSlot::PreMove ? data.preMove : data.postMove;
        snapshot.TransferData(entity, mode);
    }
    command = move.commandNumber;
    if (restoring) InvalidatePredictablesPhysics(move);
}
void PredictionState::BackupToPreMove(LocalMoveBase& move) {
    TransferPredictableData(move, PredictionCopy::Save, PredictableMoveSlot::PreMove);
}
void PredictionState::BackupToPostMove(LocalMoveBase& move) {
    TransferPredictableData(move, PredictionCopy::Save, PredictableMoveSlot::PostMove);
}
void PredictionState::RestoreToPreMove(LocalMoveBase& move) {
    TransferPredictableData(move, PredictionCopy::Restore, PredictableMoveSlot::PreMove);
    ranPostThink = false;
}
void PredictionState::RestoreToPostMove(LocalMoveBase& move) {
    TransferPredictableData(move, PredictionCopy::Restore, PredictableMoveSlot::PostMove);
    ranPostThink = false;
}
}
