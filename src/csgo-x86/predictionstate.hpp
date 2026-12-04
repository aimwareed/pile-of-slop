#pragma once
#include "localmove.hpp"
#include "predictioncopy.hpp"
#include "../aw-core-x86/circularbuffer.hpp"
#include <array>
#include <unordered_map>

namespace aw {
template<class T, int Capacity>
struct StaticVector {
    std::array<T, Capacity> values;
    unsigned int count = 0;
    auto begin() const { return values.begin(); }
    auto end() const { return begin() + count; }
};
}
namespace aw::csgo::hk {
struct ConnectionStart; struct LevelInit; struct GetUserCmd; struct PlayerPostThink;
struct ReadPacketEntities; struct RunCommand; struct RunPrediction;
}
namespace aw::csgo::mod {
struct EnemyAttackInfo {
    sdk::CSPlayer* player;
    float damage;
    Vector3 source;
    int targetIndex;
};
struct EnemyAttackCheckRequest : TypedObject<EnemyAttackCheckRequest, CallbackVars> { bool requested = false; };
enum class PredictableMoveSlot { PreMove, PostMove };

class PredictionState : public Module<PredictionState> {
public:
    virtual void PredictPlayerTick(LocalPostMove&, bool) = 0;
    virtual void PredictPlayerPostThink(LocalFinishMove&) = 0;
    virtual void RestoreClientPredictionState(LocalMoveBase&) = 0;
    virtual void RestoreToPreMove(LocalMoveBase&) = 0;
    virtual void RestoreToPostMove(LocalMoveBase&) = 0;
    virtual void BackupToPreMove(LocalMoveBase&) = 0;
    virtual void BackupToPostMove(LocalMoveBase&) = 0;
    virtual void UpdateTickTime(LocalMoveBase&) = 0;
    virtual void FindDescMapPredictables(sdk::BaseEntity*, StaticVector<sdk::BaseEntity*, 16>&) = 0;
    virtual int GetPredictablesMemoryUsage() = 0;
    virtual const std::vector<EnemyAttackInfo>& GetPotentialEnemyAttacks() = 0;
    bool IsPredicting() const { return predicting; }
    const Vector3& GetAdjustedEyePosition() const { return adjustedEye; }
protected:
    float elapsedSeconds = 0;
    bool predicting = false, skipPostThink = false;
    Vector3 preTickOrigin, adjustedOrigin, adjustedEye;
};
extern PredictionState* g_predictionState;

namespace impl {
struct PredictableCommandData {
    PredictionCopy snapshot;
    int command = -1, serverTick = -1;
};
struct PredictableLocalData {
    PredictableLocalData();
    ~PredictableLocalData();
    PredictionCopy preMove, postMove;
    CircularArray<PredictableCommandData, 150> history;
};
class PredictionState : public mod::PredictionState {
public:
    PredictionState();
    void FindDescMapPredictables(sdk::BaseEntity*, StaticVector<sdk::BaseEntity*, 16>&) override;
    int GetPredictablesMemoryUsage() override;
    const std::vector<EnemyAttackInfo>& GetPotentialEnemyAttacks() override;
    void BackupToPreMove(LocalMoveBase&) override;
    void BackupToPostMove(LocalMoveBase&) override;
    void RestoreToPreMove(LocalMoveBase&) override;
    void RestoreToPostMove(LocalMoveBase&) override;
    void PredictPlayerTick(LocalPostMove&, bool) override;
    void PredictPlayerPostThink(LocalFinishMove&) override;
    void RestoreClientPredictionState(LocalMoveBase&) override;
    void UpdateTickTime(LocalMoveBase&) override;
private:
    void FindDescMapPredictablesR(sdk::BaseEntity* root, sdk::BaseEntity* entity, sdk::datamap_t* map,
                                  StaticVector<sdk::BaseEntity*, 16>& result);
    void ResetPredictableList();
    void UpdatePredictableList(LocalMoveBase&);
    void InvalidatePredictablesPhysics(LocalMoveBase&);
    void BackupToCommandHistory(int command);
    void TransferPredictableData(LocalMoveBase&, int mode, PredictableMoveSlot);
    void OnConnectionStart(hk::ConnectionStart&);
    void OnLevelInit(hk::LevelInit&);
    void OnPreMove(LocalPreMove&);
    void OnPostMove(LocalPostMove&);
    void OnFinishMove(LocalFinishMove&);
    void OnPredictionGetUserCmd(hk::GetUserCmd&);
    void OnPrePrediction(hk::RunPrediction&);
    void OnPostPrediction(hk::RunPrediction&);
    void OnPreRunCommand(hk::RunCommand&);
    void OnPostRunCommand(hk::RunCommand&);
    void OnPrePlayerPostThink(hk::PlayerPostThink&);
    void OnPostPlayerPostThink(hk::PlayerPostThink&);
    void OnReadPacketEntities(hk::ReadPacketEntities&);
    void PredictEnemyAttacks(LocalMoveBase&);
    void PredictFlinchState(LocalMoveBase&);

    std::byte fields52[16];
    std::unordered_map<sdk::BaseEntity*, PredictableLocalData> predictables;
    int savedCommands[2]{};
    int restoredCommand = -1;
    Vector3 originalOrigin, originalVelocity;
    float originalVelocityModifier = 1, originalStamina = 0;
    Vector3 postTickOrigin;
    std::vector<EnemyAttackInfo> attacks;
    bool checkedAttacks = false;
    int buttons = 0, oldButtons = 0, lastButtons = 0, pressedButtons = 0, releasedButtons = 0;
    bool ranPostThink = false;
    int predictionCommand = 0, lastAnimationTick = 0;
    bool needsRestore = true;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(PredictableCommandData) == 20 && sizeof(PredictableLocalData) == 3024);
static_assert(sizeof(PredictionState) == 208);
#endif
}
}
namespace aw {
template<> csgo::mod::PredictionState* ModuleWithFactory<csgo::mod::PredictionState>::CreateModule();
}
