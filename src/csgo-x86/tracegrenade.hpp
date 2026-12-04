#pragma once
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <set>

namespace aw::csgo::mod {
class TraceGrenade {
public:
    bool Init(sdk::BaseCSGrenadeProjectile*);
    bool Init(sdk::CSPlayer*);
    void Process();
    float CalcDistanceToTarget();
    virtual void OnTravel(const Vector3&, const Vector3&);
    virtual void OnBounce(const Vector3&, const Vector3&);
    virtual void OnExplode(const Vector3&);
protected:
    virtual void CalcStartParameters(Vector3&, Vector3&);
    void PushEntity(const Vector3&, sdk::Trace*);

    sdk::CSPlayer* player = nullptr;
    sdk::WeaponCSBase* weapon = nullptr;
    const sdk::WeaponCSBase::WeaponData* weaponData = nullptr;
    sdk::BaseCSGrenadeProjectile* projectile = nullptr;
    sdk::CSWeaponID weaponID = static_cast<sdk::CSWeaponID>(-1);
    Vector3 position;
    float elapsed = 0, detonationTime = 0;
    int collisionGroup = 0;
    std::set<sdk::BaseEntity*> broken;
    friend class TraceGrenadeFilter;
};

class TraceGrenadeFilter {
public:
    explicit TraceGrenadeFilter(TraceGrenade* trace)
        : simple(reinterpret_cast<sdk::HandleEntity*>(trace->player), trace->collisionGroup), trace(trace) {}
    virtual bool ShouldHitEntity(sdk::BaseEntity*, int);
    virtual sdk::TraceType GetTraceType();
private:
    sdk::TraceFilterSimple simple;
    TraceGrenade* trace;
};
}
