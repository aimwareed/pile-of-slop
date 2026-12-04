#pragma once
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"

namespace aw::csgo::sdk { class CSPlayer; }
namespace aw::csgo::mod {
class TraceBullet {
public:
    virtual bool Init(sdk::CSPlayer*);
    virtual bool Init(sdk::CSPlayer*, sdk::WeaponCSBase*);
    virtual bool Process(const Vector3& from, const Vector3& to, unsigned int flags);
    virtual bool OnBulletHit(sdk::Trace*);
    virtual bool OnBulletExit(sdk::Trace*);
    virtual bool OnBulletTravel(float distance, sdk::Trace*);
    static bool ShouldIgnoreEntity(sdk::HandleEntity*);

    sdk::CSPlayer* player = nullptr;
    sdk::WeaponCSBase* weapon = nullptr;
    const sdk::WeaponCSBase::WeaponData* weaponData = nullptr;
    unsigned int flags = 0;
    Vector3 start, direction, target, position;
    float damage = 0;
    float distance = 0;
    int penetrations = 0;
    bool reachedTarget = false;
protected:
    void ClipTraceToTeammates(const sdk::Ray&, sdk::Trace*, float minDistance, float maxDistance, bool* found, float maxFraction);
    int GetPointContents(const Vector3&, int mask);
    void SetupAttackerHitboxInfo();
    bool TraceAccurate();
    bool HandleBulletPenetration(sdk::Trace&);
    bool TraceToExit(sdk::Trace&, sdk::Trace&);
    struct Capsule { Vector3 mins, maxs; float radius; };
    Capsule hitboxes[32]{};
    int hitboxCount = 0;
    Vector3 attackerCenter;
    bool hitboxesReady = false;
};
}
