#pragma once
#include "basehandle.hpp"
#include "classhelper.hpp"

namespace aw { class EulerAngles; class Matrix3x4; class Vector3; }
namespace aw::csgo::sdk {
class ClientUnknown;
class ClientRenderable {
public:
    struct VTable {
        ClientUnknown* (__thiscall *getUnknown)(ClientRenderable*);
        void* slots1to7[7];
        const void* (__thiscall *getModel)(ClientRenderable*);
        void* slots9to12[4];
        bool (__thiscall *setupBones)(ClientRenderable*, Matrix3x4*, int, int, float);
    };
    const VTable* vtable;
};
class ClientUnknown {
public:
    struct VTable {
        void* slots0to5[6];
        BaseEntity* (__thiscall *getClientEntity)(ClientUnknown*);
        BaseEntity* (__thiscall *getBaseEntity)(ClientUnknown*);
    };
    const VTable* vtable;
};
class ClientNetworkable {
public:
    struct VTable {
        ClientUnknown* (__thiscall *getUnknown)(ClientNetworkable*);
        void* slot1;
        ClientClass* (__thiscall *getClientClass)(ClientNetworkable*);
        void* slots3to4[2];
        void (__thiscall *onDataChanged)(ClientNetworkable*, int);
        void (__thiscall *preDataUpdate)(ClientNetworkable*, int);
        BaseEntity* (__thiscall *getBaseEntity)(ClientNetworkable*);
        void* slot8;
        bool (__thiscall *isDormant)(ClientNetworkable*);
        int (__thiscall *entityIndex)(ClientNetworkable*);
    };
    const VTable* vtable;
};

class Collideable {
public:
    struct VTable {
        void* slot0;
        const Vector3& (__thiscall *mins)(Collideable*);
        const Vector3& (__thiscall *maxs)(Collideable*);
        void* slots3to13[11];
        int (__thiscall *getCollisionGroup)(Collideable*);
    };
    const VTable* vtable;
};
class ClientAlphaProperty {
public:
    struct VTable {
        void* slots0to1[2];
        void (__thiscall *setRenderFX)(ClientAlphaProperty*, int effect, int mode, float startTime, float duration);
    };
    const VTable* vtable;
};
class BaseAnimating;
class BaseEntity {
public:
    static RecvTable* __init_DT_BaseEntity();
    static RecvTable* __table_DT_BaseEntity;
    static int __init_GetAngRotation();
    static int __prop_GetAngRotation;
    static int __init_GetCollisionGroup();
    static int __prop_GetCollisionGroup;
    static int __init_GetEFlags();
    static int __prop_GetEFlags;
    static int __init_GetEffects();
    static int __prop_GetEffects;
    static int __init_GetMoveChild();
    static int __prop_GetMoveChild;
    static int __init_GetMoveParent();
    static int __prop_GetMoveParent;
    static int __init_GetMovePeer();
    static int __prop_GetMovePeer;
    static int __init_GetMoveType();
    static int __prop_GetMoveType;
    static int __init_GetOldSimulationTime();
    static int __prop_GetOldSimulationTime;
    static int __init_GetOrigin();
    static int __prop_GetOrigin;
    static int __init_GetOwnerEntity();
    static int __prop_GetOwnerEntity;
    static int __init_GetRenderColor();
    static int __prop_GetRenderColor;
    static int __init_GetRenderFX();
    static int __prop_GetRenderFX;
    static int __init_GetRenderMode();
    static int __prop_GetRenderMode;
    static int __init_GetSimulationTime();
    static int __prop_GetSimulationTime;
    static int __init_GetTeamNumberImpl();
    static int __prop_GetTeamNumberImpl;
    struct VTable {
        void* slots0to1[2];
        const BaseHandle& (__thiscall *getRefEHandle)(const BaseEntity*);
        Collideable* (__thiscall *getCollideable)(BaseEntity*);
        ClientNetworkable* (__thiscall *getNetworkable)(BaseEntity*);
        void* slots5to8[4];
        ClientAlphaProperty* (__thiscall *getAlphaProperty)(BaseEntity*);
        const Vector3& (__thiscall *getAbsOrigin)(BaseEntity*);
        const Vector3& (__thiscall *getAbsAngles)(BaseEntity*);
        void* slots12to16[5];
        datamap_t* (__thiscall *getPredDescMap)(BaseEntity*);
        void* slots18to43[26];
        BaseAnimating* (__thiscall *getBaseAnimating)(BaseEntity*);
        void* slots45to74[30];
        void (__thiscall *setModelIndex)(BaseEntity*, int);
    };
    const VTable* vtable;
    ClientRenderable renderable;
    ClientNetworkable networkable;
    int __offset_GetGroundEntity();
    int __offset_GetWaterType();
    int __offset_GetVelocity();
    int __offset_GetAbsVelocity(), __offset_GetNetworkAngles();
    static unsigned int __init_m_PhysicsSimulate(), m_PhysicsSimulate;
    static unsigned int __init_m_ResetLatched(), m_ResetLatched;
    static unsigned int __init_m_nSimulationTick(), m_nSimulationTick;
    static unsigned int __init_m_SetAbsAngles();
    static unsigned int __init_m_SetAbsOrigin();
    static unsigned int __init_m_LatchInterpolatedVariables(), m_LatchInterpolatedVariables;
    static unsigned int __init_m_PhysicsSolidMaskForEntity(), m_PhysicsSolidMaskForEntity;
    static unsigned int __init_m_ShouldCollide(), m_ShouldCollide;
    static unsigned int __init_m_VisibilityBits(), m_VisibilityBits;
    static void (__thiscall *m_SetAbsAngles)(BaseEntity*, const EulerAngles&);
    static void (__thiscall *m_SetAbsOrigin)(BaseEntity*, const Vector3&);
    bool IsBaseClass(RecvTable* table, bool includeDerived);
    template<class T> bool IsA(bool includeDerived);
    static unsigned int __init_m_EstimateAbsVelocity(), m_EstimateAbsVelocity;
    void EstimateAbsVelocity(Vector3& velocity);
    static unsigned int __init_s_entityClassMap(), s_entityClassMap;
    static unsigned int __init_m_IsNPC(), m_IsNPC;
    static unsigned int __init_m_GetMaxHealth(), m_GetMaxHealth;
    int GetTeamNumber();
    Vector3 GetWorldSpaceCenter(const Vector3* origin = nullptr);
    template<class T> T& Property(int offset) {
        return *reinterpret_cast<T*>(reinterpret_cast<std::byte*>(this) + offset);
    }
    template<class T> const T& Property(int offset) const {
        return *reinterpret_cast<const T*>(reinterpret_cast<const std::byte*>(this) + offset);
    }
};

struct StudioHdr;
struct StudioHitbox;
struct StudioHitboxSet;
enum class Activity : int;
class ModelHdr;
class AnimationLayer {
public:
    float animationTime, fadeOutTime;
    ModelHdr* dispatchModel;
    int dispatchFrom, dispatchTo;
    int order;
    int sequence;
    float previousCycle, weight, weightRate, playbackRate, cycle;
    BaseEntity* owner;
    int invalidateFlags;
};
class BaseAnimating : public BaseEntity {
public:
    static int m_nMostRecentModelBoneCounter;
    static unsigned int __init_m_flLastBoneSetupTime(), m_flLastBoneSetupTime;
    static unsigned int __init_m_BoneSetupMutex(), m_BoneSetupMutex;
    static unsigned int __init_m_LockBoneSetup();
    static unsigned int __init_m_SetupBonesModelCounter(), m_SetupBonesModelCounter;
    static unsigned int __init_m_ClampBonesBoundingBox(), m_ClampBonesBoundingBox;
    static unsigned int __init_m_GetSequenceCycleRate(), m_GetSequenceCycleRate;
    static unsigned int __init_m_UpdateClientSideAnimation(), m_UpdateClientSideAnimation;
    static int* g_iModelBoneCounter;
    static void (__thiscall *m_LockBoneSetup)(BaseAnimating*);
    static int __init_GetAttachment();
    static int __prop_GetAttachment;
    static int __init_GetCachedBoneData();
    static int __prop_GetCachedBoneData;
    static int __init_GetCycle();
    static int __prop_GetCycle;
    static int __init_GetModelScale();
    static int __prop_GetModelScale;
    static int __init_GetModelScaleType();
    static int __prop_GetModelScaleType;
    static int __init_GetPoseParameter();
    static int __prop_GetPoseParameter;
    static int __init_GetSequence();
    static int __prop_GetSequence;
    int __offset_GetPlaybackRate(), __offset_GetEncodedController();
    static unsigned int __init_m_LookupBone(), m_LookupBone;
    static unsigned int __init_m_bCanUseFastPath(), m_bCanUseFastPath;
    int LookupBone(const char* name);
    ModelHdr* GetModelPtr();
    StudioHdr* GetStudioHdr();
    StudioHitboxSet* GetHitboxes();
    StudioHitbox* GetHitbox(int index);
    StudioHitbox* GetHitboxByGroup(int group);
    AnimationLayer* GetAnimLayer(int index);
    Activity GetLayerActivity(int index);
    static RecvTable* __init_DT_BaseAnimating();
    static RecvTable* __table_DT_BaseAnimating;
    static int __init_GetHitboxSet(), __prop_GetHitboxSet;
    static unsigned int __init_m_AnimLayers(), __init_m_GetModelPtr(), __init_m_GetSequenceActivity();
    static unsigned int m_AnimLayers, m_GetModelPtr, m_GetSequenceActivity;
};
class BasePlayer : public BaseAnimating {
public:
    int __offset_GetWaterJumpTime();
    static unsigned int __init_m_surfaceFriction(), m_surfaceFriction;
    static int __init_IsDucked();
    static int __prop_IsDucked;
    static int __init_IsDucking();
    static int __prop_IsDucking;
    int __offset_GetButtons();
    int __offset_GetButtonsLast(), __offset_GetButtonsPressed(), __offset_GetButtonsReleased(), __offset_GetOldButtons();
    static unsigned int __init_m_CommandContext(), m_CommandContext;
    static unsigned int __init_m_PostThink(), m_PostThink;
    static unsigned int __init_m_CalcView(), m_CalcView;
    static unsigned int __init_m_EyeAngles(), m_EyeAngles;
    static int m_EyePosition;
    static unsigned int __init_m_IntermediateDataCount(), m_IntermediateDataCount;
    static unsigned int __init_m_surfaceData(), m_surfaceData;
    float GetTimeBase();
    bool IsAlive();
    bool IsBot();
    bool IsOnGround();
    const BaseHandle& GetObserverTarget() const;

    static RecvTable* __init_DT_BasePlayer();
    static RecvTable* __table_DT_BasePlayer;
    static int __init_GetObserverTarget(), __init_GetFlags(), __init_GetLifeState(), __init_GetTickBase();
    static int __prop_GetObserverTarget, __prop_GetFlags, __prop_GetLifeState, __prop_GetTickBase;
    static int __init_GetAimPunchAngle();
    static int __prop_GetAimPunchAngle;
    static int __init_GetAimPunchAngleVel();
    static int __prop_GetAimPunchAngleVel;
    static int __init_GetDefaultFOV();
    static int __prop_GetDefaultFOV;
    static int __init_GetDuckAmount();
    static int __prop_GetDuckAmount;
    static int __init_GetDuckSpeed();
    static int __prop_GetDuckSpeed;
    static int __init_GetFinalPredictedTick();
    static int __prop_GetFinalPredictedTick;
    static int __init_GetFOV();
    static int __prop_GetFOV;
    static int __init_GetHealth();
    static int __prop_GetHealth;
    static int __init_GetLadderNormal();
    static int __prop_GetLadderNormal;
    static int __init_GetMaxSpeed();
    static int __prop_GetMaxSpeed;
    static int __init_GetObserverMode();
    static int __prop_GetObserverMode;
    static int __init_GetPlayerState();
    static int __prop_GetPlayerState;
    static int __init_GetViewModels();
    static int __prop_GetViewModels;
    static int __init_GetViewOffset();
    static int __prop_GetViewOffset;
    static int __init_GetViewPunchAngle();
    static int __prop_GetViewPunchAngle;
    static int __init_GetWaterLevel();
    static int __prop_GetWaterLevel;
};

class CSGOPlayerAnimState {
public:
    std::byte fields0[836];
    int animSetVersion;
};
class BoneSnapshot { public: static int m_updateTime; };
class CSPlayer : public BasePlayer {
public:
    static unsigned int __init_m_duckUntilOnGround(), m_duckUntilOnGround;
    static void Init();
    static int m_useNewAnimState, m_animLodFlags, m_boneSnapshot1, m_boneSnapshot2;
    static unsigned int m_newAnimStateUpdate;
    CSGOPlayerAnimState*& GetAnimState();
    static int __init_HasDefuser(), __prop_HasDefuser;
    bool IsEnemyTo(BaseEntity* entity);
    Vector3 ReplicateViewOffset();
    float TraceAttack(CSPlayer* attacker, float damage, int group);
    float TraceDamage(float damage, float armorRatio, int group, float headshotMultiplier);
    static RecvTable* __init_DT_CSPlayer();
    static RecvTable* __table_DT_CSPlayer;
    static int __init_ArmorValue(), __prop_ArmorValue;
    static int __init_HasHelmet(), __prop_HasHelmet;
    static int __init_HasGunGameImmunity(), __prop_HasGunGameImmunity;
    static int __init_HasHeavyArmor(), __prop_HasHeavyArmor;
    static int __init_GetAccount();
    static int __prop_GetAccount;
    static int __init_GetEyeAngles();
    static int __prop_GetEyeAngles;
    static int __init_GetFlashAlpha();
    static int __prop_GetFlashAlpha;
    static int __init_GetFlashDuration();
    static int __prop_GetFlashDuration;
    static int __init_GetFlashMaxAlpha();
    static int __prop_GetFlashMaxAlpha;
    static int __init_GetHasMovedSinceSpawn();
    static int __prop_GetHasMovedSinceSpawn;
    static int __init_GetLowerBodyYawTarget();
    static int __prop_GetLowerBodyYawTarget;
    static int __init_GetMolotovDamageTime();
    static int __prop_GetMolotovDamageTime;
    static int __init_GetMoveState();
    static int __prop_GetMoveState;
    static int __init_GetShotsFired();
    static int __prop_GetShotsFired;
    static int __init_GetStamina();
    static int __prop_GetStamina;
    static int __init_GetSurvivalTeam();
    static int __prop_GetSurvivalTeam;
    static int __init_GetThirdpersonRecoil();
    static int __prop_GetThirdpersonRecoil;
    static int __init_GetVelocityModifier();
    static int __prop_GetVelocityModifier;
    static int __init_IsDefusing();
    static int __prop_IsDefusing;
    static int __init_IsPlayerGhost();
    static int __prop_IsPlayerGhost;
    static int __init_IsScoped();
    static int __prop_IsScoped;
    static int __init_IsStrafing();
    static int __prop_IsStrafing;
    static int __init_IsWalking();
    static int __prop_IsWalking;
};

struct EntityCacheInfo {
    ClientNetworkable* networkable;
    unsigned short index, dormant;
};
class ClientEntityList {
public:
    struct VTable {
        void* slot0;
        ClientNetworkable* (__thiscall *getClientNetworkableFromHandle)(ClientEntityList*, unsigned int);
        ClientNetworkable* (__thiscall *getNetworkableFromHandle)(ClientEntityList*, unsigned int);
        BaseEntity* (__thiscall *getClientEntity)(ClientEntityList*, int);
        void* slots4to5[2];
        int (__thiscall *getHighestEntityIndex)(ClientEntityList*);
        void* slots7to8[2];
        EntityCacheInfo* (__thiscall *getEntityCache)(ClientEntityList*);
    };
    const VTable* vtable;
    static ClientEntityList* Get();
    static ClientEntityList* GetDynamic();
    static ClientEntityList* s_ptr;
};

class BaseCombatCharacter {
public:
    static void Init();
    static int m_Weapon_ShootPosition;
    static RecvTable* __init_DT_BaseCombatCharacter();
    static RecvTable* __table_DT_BaseCombatCharacter;
    static int __init_GetActiveWeapon();
    static int __prop_GetActiveWeapon;
    static int __init_LastHitGroup(), __prop_LastHitGroup;
    static int __init_GetLastInjuryRelativeDirection();
    static int __prop_GetLastInjuryRelativeDirection;
    static int __init_GetMyWeapons();
    static int __prop_GetMyWeapons;
    static int __init_GetMyWearables();
    static int __prop_GetMyWearables;
    static int __init_GetNextAttack();
    static int __prop_GetNextAttack;
    static int __init_GetTimeOfLastInjury();
    static int __prop_GetTimeOfLastInjury;
};
} // namespace aw::csgo::sdk
