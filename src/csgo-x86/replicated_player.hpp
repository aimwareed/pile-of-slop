#pragma once
#include "replicated_animation.hpp"

namespace aw::csgo::hk { struct AnimLayerVar; struct GroundAccelLinearFracLastTime; }
namespace aw::csgo::sdk { enum class DataUpdateType : int; class UserCmd; }
namespace aw::csgo::mod {
namespace impl { class ReplicatedGameState; }
enum class ReplicatedType { Local = 1, Team = 2, Enemy = 3 };
class alignas(16) ReplicatedPlayer {
public:
    explicit ReplicatedPlayer(sdk::CSPlayer* entity);
    virtual ~ReplicatedPlayer();
    virtual ReplicatedType GetType() = 0;
    virtual void PostDataUpdate(sdk::DataUpdateType);
    virtual bool PostDataUpdateStart();
    virtual void PostDataUpdateEnd();
    virtual void AnimLayerUpdate(hk::AnimLayerVar&);
    virtual void AnimLayerUpdate(int index, sdk::RecvProxyData*);
    virtual Vector3& GetAbsOrigin();
    virtual EulerAngles& GetAbsAngles();
    virtual EulerAngles& GetEyeAngles();
    virtual std::array<float, 24>& GetPoseParams();
    virtual ReplicatedAnimLayers& GetAnimLayers();
    void SetupBones(Matrix3x4* output, int count, int mask);

    std::byte fields4[12];
    sdk::BaseHandle handle;
    sdk::CSPlayer* player;
    int updates = 0;
    ReplicatedAnimLayers networkLayers{};
    ReplicatedBoneState bones;
    ReplicatedAnimState animation;
    int cacheFrame = 0, cachedMask = 0, requestedMask = 0, previousMask = 0;
    std::byte fields4552[8];
    std::array<Matrix3x4, 256> cachedBones;
    std::vector<sdk::AttachmentData> attachments;
    float lastDeadServerTime = 0;
};
class ReplicatedLocalPlayer : public ReplicatedPlayer {
    friend class TraceBullet;
    friend class impl::ReplicatedGameState;
public:
    explicit ReplicatedLocalPlayer(sdk::CSPlayer* entity);
    ReplicatedType GetType() override;
    EulerAngles& GetAbsAngles() override;
    EulerAngles& GetEyeAngles() override;
    std::array<float, 24>& GetPoseParams() override;
    ReplicatedAnimLayers& GetAnimLayers() override;
    void PostDataUpdate(sdk::DataUpdateType) override;
    void PreMove(sdk::UserCmd*), PostMove(sdk::UserCmd*);
    void ResimulatePredictedFrame(int command), RestoreEntityToPredictedFrame(int command);
    void PostThink(int command, EulerAngles& angles, bool sendPacket, bool update, bool predicted);
    void CalcEyePosition(Vector3&, const EulerAngles&), CalcViewPosition(Vector3&);
    float CalcTargetPitch();
    void SetupFakeBones(Matrix3x4*);
    Vector3 eyePosition;
private:
    void DoAnimationEvent(sdk::PlayerAnimEvent_t);
    alignas(16) std::array<Matrix3x4, 256> predictedBones;
    ReplicatedAnimState transmittedAnimation;
    alignas(16) std::array<Matrix3x4, 256> transmittedBones;
    Vector3 transmittedOrigin;
    EulerAngles transmittedAngles;
    EulerAngles preUpdateAngles;
    EulerAngles modelAngles, eyeAngles;
    std::array<float, 24> pose{};
    ReplicatedAnimLayers layers{};
    bool wasGrounded = false;
    float previousAttackTime = 0;
    int previousShots = 0;
    bool pinPulled = false, reloading = false;
    struct PredictedFrame {
        int command = 0;
        bool sent = false, updated = false;
        EulerAngles angles;
        ReplicatedAnimState animation{nullptr, nullptr}, transmitted{nullptr, nullptr};
    };
    std::array<PredictedFrame, 150> history{};
};
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(ReplicatedPlayer) == 16864 && sizeof(ReplicatedLocalPlayer) == 546336);
#endif
class ReplicatedTeamPlayer : public ReplicatedPlayer {
public:
    explicit ReplicatedTeamPlayer(sdk::CSPlayer* entity);
    ReplicatedType GetType() override;
    void PostDataUpdate(sdk::DataUpdateType) override;
    bool PostDataUpdateStart() override;
private:
    struct Record {
        float simulationTime;
        Vector3 origin, velocity;
        EulerAngles eyeAngles;
    };
    std::array<Record, 32> history{};
    unsigned int count = 0;
};
}
