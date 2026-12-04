#pragma once
#include "tracebullet.hpp"
#include "../aw-core-x86/matrix3x4.hpp"

namespace aw::csgo::sdk { struct StudioHitbox; struct StudioHitboxSet; }
namespace aw::csgo::mod {
class TraceHitChance;
class TraceHitboxScan {
public:
    void Init(sdk::CSPlayer*, sdk::WeaponCSBase*, const Vector3&, sdk::CSPlayer*, Matrix3x4*);
    void AddShootPos(const Vector3&);
    void AddScanMatrix(Matrix3x4*);
    static void GetHitboxTransform(sdk::StudioHitbox*, Matrix3x4*, Matrix3x4&);
    void Process(sdk::StudioHitbox*, sdk::StudioHitboxSet*, TraceHitChance*, bool penetration, bool centerOnly);

    sdk::CSPlayer* shooter{};
    sdk::WeaponCSBase* weapon{};
    const sdk::WeaponCSBase::WeaponData* weaponData{};
    Vector3 positions[2];
    unsigned positionCount{};
    sdk::CSPlayer* target{};
    Matrix3x4* matrices[3]{};
    unsigned matrixCount{};
    struct Capsule { Vector3 mins, maxs; float radius; };
    Capsule capsules[3]{};
    unsigned capsuleCount{}, traceFlags{};
    TraceBullet trace;
    unsigned field1152{};
    Vector3 point;
    float damage{};
    int hitGroup{};
    float hitChance{}, edgeDamage{};
    bool penetrated{}, field1185{}, spreadTooLarge{};
};
}
