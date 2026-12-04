#pragma once
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/animation.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include <array>
#include <memory>

namespace aw::csgo::sdk { class MDLCache; class IKContext; }
namespace aw::csgo::sdk {
enum animstate_layer_t : int {
    AimMatrix, WeaponAction, WeaponActionRecrouch, Adjust, JumpOrFall, LandOrClimb, Movement,
    StrafeChange, WholeBody, Flashed, Flinch, AliveLoop, Lean
};
enum PlayerAnimEvent_t : int;
class RecvProxyData;
enum animstate_pose_param_idx_t : int;
class SendProp;
extern const int s_animLayerOrderDefault[13], s_animLayerOrderWeaponPost[13];
}
namespace aw::csgo::mod {
struct AnimLayerSendProps { sdk::SendProp* props[7]{}; };
extern AnimLayerSendProps g_animLayerProps;
// The preview embeds both states. Offsets and extents come from its constructor
// and the arguments passed to SetupBones. Unnamed regions belong to the simulator.
class ReplicatedAnimLayers {
public:
    sdk::AnimationLayer* GetOverlay(int index, bool byOrder);
    std::array<sdk::AnimationLayer, 15> layers;
    int count;
};
class BoneMergeCache {
public:
    void Init(sdk::ModelHdr* source, sdk::ModelHdr* target);
    sdk::ModelHdr* sourceModel = nullptr;
    sdk::StudioHdr* sourceStudio = nullptr;
    sdk::ModelHdr* targetModel = nullptr;
    sdk::StudioHdr* targetStudio = nullptr;
    std::array<float, 24> poseValues{};
    std::array<int, 24> poseMap{};
    std::array<unsigned short, 256> boneMap{};
    struct Pair { short source, target; };
    std::array<Pair, 256> pairs;
    int pairCount = 0;
};
class ReplicatedBoneState {
public:
    ReplicatedBoneState();
    ~ReplicatedBoneState();
    bool IsValid();
    void UpdateFromCSPlayer(sdk::CSPlayer* player, float interval, float time);
    void UpdateFromCustom(sdk::ModelHdr* model, sdk::ModelHdr* weapon, float interval, float time);
    void SetupBones(const Vector3& origin, const EulerAngles& modelAngles, const EulerAngles& eyeAngles,
                    std::array<float, 24>& pose, ReplicatedAnimLayers& layers, Matrix3x4* bones, int mask);
    void SetupBones_AttachmentHelper(Matrix3x4* bones, std::vector<sdk::AttachmentData>& attachments);
    void SetupBones_DispatchOnly(ReplicatedAnimLayers& layers);
    void GetSkeleton(sdk::ModelHdr* model, Vector3* positions, QuaternionAligned* rotations, int mask,
        const Vector3& origin, const EulerAngles& angles, std::array<float, 24>& pose, ReplicatedAnimLayers& layers);
    void CalculateIKLocks(const Vector3& origin, const EulerAngles& angles);
    void ClampBonesBoundingBox(Matrix3x4* bones, int mask, const Vector3& origin, const EulerAngles& eye);
    float GetLayerSequenceCycleRate(sdk::AnimationLayer* layer, int sequence, std::array<float, 24>& pose);
    bool UpdateDispatchLayer(sdk::AnimationLayer* layer, sdk::ModelHdr* weapon, int sequence);
    bool locked = false;
    int team = 2;
    sdk::ModelHdr* model = nullptr;
    sdk::ModelHdr* weaponModel = nullptr;
    Vector3 origin, previousOrigin, velocity, previousVelocity, estimatedVelocity, viewOffset;
    float serverTime = 0, simulationTime = 0, scale = 1;
    float duckAmount = 0, thirdPersonRecoil = 0;
    int collisionGroup = 8;
    Vector3 mins, maxs;
    std::byte fields136[8]{};
    float boneControllers[4]{};
    std::unique_ptr<sdk::IKContext> ik;
    int boneFrame = 0;
    BoneMergeCache merge;
    int head = -1, spine = -1, ankleLeft = -1, ankleRight = -1;
    bool local = false;
    int buttons = 0;
    sdk::BaseHandle ground;
    int flags = 0, previousFlags = 0, currentFlags = 0;
    Vector3 ladderNormal;
    bool defusing = false, hasDefuser = false;
    bool strafing = false, walking = false, scoped = false;
    int moveState = 0, moveType = 0, modelIndex = -1, animSetVersion = -1;
    int weaponType = 0, itemDefinition = 42;
};
class ReplicatedBoneStateBackup {
public:
    explicit ReplicatedBoneStateBackup(ReplicatedBoneState* state);
    ~ReplicatedBoneStateBackup();
private:
    ReplicatedBoneState* state;
    Vector3 origin, previousOrigin, velocity, previousVelocity, estimatedVelocity;
    float serverTime, simulationTime;
    sdk::BaseHandle ground;
    int flags;
};
class ReplicatedAnimState {
public:
    ReplicatedAnimState(ReplicatedBoneState* state, sdk::CSPlayer* player);
    ~ReplicatedAnimState();
    void Update(float yaw, float pitch);
    void Reset();
    bool CacheSequences();
    void OnEnterPVS(sdk::CSPlayer* player);
    void CopyFrom(const ReplicatedAnimState& other);
    float GetLayerCycle(sdk::animstate_layer_t layer);
    float GetLayerWeight(sdk::animstate_layer_t layer);
    float GetLayerIdealWeightFromSeqCycle(sdk::animstate_layer_t layer);
    bool IsLayerSequenceCompleted(sdk::animstate_layer_t layer);
    bool LayerSequenceHasActMod(sdk::animstate_layer_t layer, const char* name);
    void SetLayerSequence(sdk::animstate_layer_t layer, int sequence);
    void SetLayerWeight(sdk::animstate_layer_t layer, float weight);
    void SetLayerWeightRate(sdk::animstate_layer_t layer, float previous);
    void UpdateAnimLayer(sdk::animstate_layer_t layer, int sequence, float rate, float weight, float cycle);
    void ApplyLayerOrderPreset(const int* order, bool force);
    void UpdateLayerOrderPreset(sdk::animstate_layer_t layer, int sequence);
    void SetPoseMappingParameter(sdk::animstate_pose_param_idx_t param, float input);
    float GetPoseMappingParameter(sdk::animstate_pose_param_idx_t param);
    void ModifyEyePosition(Vector3& position, Matrix3x4* bones);
    const char* GetWeaponPrefix();
    sdk::Activity GetLayerActivity(sdk::animstate_layer_t layer);
    int SelectSequenceFromActMods(sdk::Activity activity);
    void AddActivityModifier(const char* modifier);
    void UpdateActivityModifiers();
    float SimulatedRandomFloat(float low, float high);
    void ProcessNetworkedLayers(ReplicatedAnimLayers& networked, bool compareCompressed);
    void OnAnimLayerNetworked(int index, sdk::RecvProxyData* data);
    void DoAnimationEvent(sdk::PlayerAnimEvent_t event, int data);
    void SetUpVelocity();
    void SetUpAimMatrix();
    void SetUpWeaponAction();
    void SetUpMovement();
    void SetUpAliveloop();
    void SetUpWholeBodyAction();
    void SetUpFlashedReaction();
    void SetUpFlinch();
    void SetUpLean();
    ReplicatedBoneState* state;
    sdk::CSPlayer* player;
    EulerAngles angles;
    std::array<float, 24> pose;
    ReplicatedAnimLayers layers;
    bool strafing = false;
    const int* layerOrder;
    bool firstUpdate;
    float flashStartTime, flashEndTime;
    struct AimTransition {
        float validTime = 0, invalidTime = 0, blendIn = 0.3f, blendOut = 0.3f, blend = 0;
    } standWalk, standRun, crouchWalk;
    int cachedModelIndex = -1;
    sdk::BaseEntity* weapon;
    sdk::BaseEntity* previousWeapon;
    float lastUpdateTime;
    int lastUpdateFrame;
    float deltaTime, eyeYaw, eyePitch, footYaw;
    float previousFootYaw, moveYaw, idealMoveYaw, moveYawDelta, field1092;
    float primaryCycle, moveWeight, field1104;
    float duckAmount, duckOffset, field1116;
    Vector3 position, previousPosition;
    Vector3 smoothVelocity, direction, lastDirection;
    float planarSpeed, verticalSpeed, speedAsRun, speedAsWalk, speedAsCrouch, movingTime, stillTime;
    bool onGround, jumping;
    float nextLowerBodyUpdate, lowerBodyYaw;
    bool field1220, landing;
    float field1224, timeInAir, leftGroundHeight, landMultiplier, runBlend;
    bool justLanded, justLeftGround;
    float groundBlend;
    bool onLadder;
    float ladderWeight, ladderSpeed;
    bool walkTransition, defusing, planting;
    std::byte field1267;
    bool adjusting;
    std::vector<sdk::UtlSymbol> activityModifiers;
    float field1284, lastInjuryTime, lastLeanSampleTime;
    Vector3 lastLeanVelocity, acceleration, smoothedAcceleration;
    float leanWeight, fields1336[2];
    bool flashed;
    float strafeWeight, field1352, strafeCycle;
    int strafeSequence;
    bool strafeActive;
    float strafeTime, field1372;
    bool flags1376[2];
    sdk::animstate_pose_param_cache_t poseMapping[20];
    bool deployRateLimited;
    float field1624, staticApproachSpeed;
    int previousMoveState;
    float transitionPenalty, field1640, minYaw, maxYaw, minPitch, maxPitch;
    int animSetVersion = 2;
private:
    ReplicatedAnimState& operator=(const ReplicatedAnimState& other);
};
class ReplicatedPlayerLock {
public:
    ReplicatedPlayerLock(ReplicatedBoneState* state, sdk::CSPlayer* player, float interval, float time);
    ReplicatedPlayerLock(ReplicatedBoneState* state, sdk::ModelHdr* model, sdk::ModelHdr* weapon, float interval, float time);
    ~ReplicatedPlayerLock();
private:
    ReplicatedBoneState* state;
    sdk::MDLCache* cache;
};
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(ReplicatedAnimState) == 1664 && sizeof(ReplicatedBoneState) == 2000);
#endif
}
