#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/matrix3x4.hpp"
#include <array>
#include <memory>
#include <unordered_map>
#include <vector>

namespace aw::csgo::sdk { class BaseEntity; class BasePlayer; class CSPlayer; struct Color; }
namespace aw::csgo::hk {
struct OnRemoveEntityCallback; struct AnimLayerVar; struct GroundAccelLinearFracLastTime;
struct PlayerPostDataUpdate; struct PlayerSetupBones; struct PlayerLatchInterpVars; struct GameEvent;
struct DrawModel; struct FrameEnd; struct PostViewDrawScene; struct ReadPacketEntities; struct PostNetworkDataReceived;
}
namespace aw::csgo::mod {
class ReplicatedPlayer; class ReplicatedLocalPlayer; class ReplicatedTeamPlayer; class ReplicatedEnemyPlayer;
class ReplicatedGameState : public Module<ReplicatedGameState> {
public:
    using Players = std::unordered_map<sdk::CSPlayer*, std::unique_ptr<ReplicatedPlayer>>;
    struct ShotMatrix {
        int modelHandle;
        alignas(16) std::array<Matrix3x4, 256> matrices;
        float realtime;
    };
    static_assert(sizeof(ShotMatrix) == 0x3020);
    virtual ReplicatedPlayer* GetPlayer(sdk::CSPlayer*) = 0;
    virtual ReplicatedLocalPlayer* GetLocalPlayer() = 0;
    virtual ReplicatedTeamPlayer* GetTeamPlayer(sdk::CSPlayer*) = 0;
    virtual ReplicatedEnemyPlayer* GetEnemyPlayer(sdk::CSPlayer*) = 0;
    virtual const Players& GetAllPlayers() = 0;
    virtual float GetCorrectTime() = 0;
    virtual float GetLerpTime() = 0;
    virtual int GetTickCountForSimulationTime(float) = 0;
    virtual float ClampSimulationTimeDelta(float) = 0;
    virtual bool IsLagCompensationDisabled() = 0;
    virtual void SetTickBase(int) = 0;
    virtual void SetServerTick(int) = 0;
    virtual int GetServerTick() = 0;
    virtual float GetServerTime() = 0;
    virtual int GetTickBase() = 0;
    virtual float GetTimeBase() = 0;
    virtual int GetMaxChokeCmds() = 0;
    virtual float GetMaxUnlag() = 0;
    virtual float GetFrameTime() = 0;
    virtual const std::vector<ShotMatrix>& GetShotMatrices() = 0;
    virtual void LogShotMatrix(sdk::BasePlayer*, Matrix3x4*) = 0;
    virtual void DrawClientHitboxes(sdk::CSPlayer*, float, sdk::Color, Matrix3x4*) = 0;
    virtual void DrawSkeleton(sdk::CSPlayer*, float, sdk::Color, Matrix3x4*) = 0;
};
extern ReplicatedGameState* g_replicatedState;
namespace impl {
class ReplicatedGameState : public mod::ReplicatedGameState {
public:
    ReplicatedGameState();
    ReplicatedPlayer* GetPlayer(sdk::CSPlayer*) override;
    ReplicatedLocalPlayer* GetLocalPlayer() override;
    ReplicatedTeamPlayer* GetTeamPlayer(sdk::CSPlayer*) override;
    ReplicatedEnemyPlayer* GetEnemyPlayer(sdk::CSPlayer*) override;
    const Players& GetAllPlayers() override;
    float GetCorrectTime() override;
    float GetLerpTime() override;
    int GetTickCountForSimulationTime(float) override;
    float ClampSimulationTimeDelta(float) override;
    bool IsLagCompensationDisabled() override;
    void SetTickBase(int) override;
    void SetServerTick(int) override;
    int GetServerTick() override;
    float GetServerTime() override;
    int GetTickBase() override;
    float GetTimeBase() override;
    int GetMaxChokeCmds() override;
    float GetMaxUnlag() override;
    float GetFrameTime() override;
    const std::vector<ShotMatrix>& GetShotMatrices() override;
    void LogShotMatrix(sdk::BasePlayer*, Matrix3x4*) override;
    void DrawClientHitboxes(sdk::CSPlayer*, float, sdk::Color, Matrix3x4*) override;
    void DrawSkeleton(sdk::CSPlayer*, float, sdk::Color, Matrix3x4*) override;
private:
    ReplicatedPlayer* AddPlayer(sdk::CSPlayer*);
    void RemovePlayer(sdk::BaseEntity*);
    void UpdateTimes(), UpdateLagCompensationVar();
    void OnRemoveEntity(hk::OnRemoveEntityCallback&);
    void OnAnimLayerVar(hk::AnimLayerVar&);
    void OnGroundAccelLinearFracLastTime(hk::GroundAccelLinearFracLastTime&);
    void OnPostDataUpdateStart(hk::PlayerPostDataUpdate&), OnPostDataUpdateEnd(hk::PlayerPostDataUpdate&);
    void OnSetupBonesStart(hk::PlayerSetupBones&), OnSetupBonesEnd(hk::PlayerSetupBones&);
    void OnLatchInterpVars(hk::PlayerLatchInterpVars&);
    void OnGameEvent(hk::GameEvent&);
    void OnPreDrawModel(hk::DrawModel&), OnPostDrawModel(hk::DrawModel&);
    void OnDrawModel_Ghost(hk::DrawModel&, sdk::CSPlayer*), OnDrawModel_Backtrack(hk::DrawModel&, sdk::CSPlayer*);
    void OnFrameEnd(hk::FrameEnd&), OnPostViewDrawScene(hk::PostViewDrawScene&);
    void OnReadPacketEntities(hk::ReadPacketEntities&), OnPostNetworkDataReceived(hk::PostNetworkDataReceived&);
    std::byte fields8[16];
    Players players;
    bool lagCompensation = true;
    double nextLagCheck = 0;
    int tickBase = 0;
    float timeBase = 0, lerpTime = 0, maxUnlag = 0;
    int serverTick = 0;
    float serverTime = 0, correctTime = 0, frameTime = 0;
    std::vector<ShotMatrix> shots;
    int drawnFrame = 0;
};
}
}
namespace aw {
template<> csgo::mod::ReplicatedGameState* ModuleWithFactory<csgo::mod::ReplicatedGameState>::CreateModule();
}
