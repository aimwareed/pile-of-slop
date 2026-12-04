#include "tracehitboxscan.hpp"
#include "tracehitchance.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace aw::csgo::mod {
namespace {
constexpr float epsilon = std::numeric_limits<float>::epsilon();
Vector3 delta(const Vector3& a, const Vector3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vector3 offset(const Vector3& p, const Vector3& v, float scale = 1.0f) {
    return {p.x + v.x * scale, p.y + v.y * scale, p.z + v.z * scale};
}
Vector3 scaled(const Vector3& p, float scale) {
    return {p.x * scale, p.y * scale, p.z * scale};
}
}

void TraceHitboxScan::AddScanMatrix(Matrix3x4* bones) {
    matrices[matrixCount++] = bones;
}

void TraceHitboxScan::AddShootPos(const Vector3& position) {
    positions[positionCount++] = position;
}

void TraceHitboxScan::GetHitboxTransform(sdk::StudioHitbox* box, Matrix3x4* bones, Matrix3x4& out) {
    out = bones[box->bone];
    if (box->rotation.pitch != 0 || box->rotation.yaw != 0 || box->rotation.roll != 0)
        out = Matrix3x4(box->rotation, {}).ConcatTransforms(out);
}

void TraceHitboxScan::Init(sdk::CSPlayer* attacker, sdk::WeaponCSBase* active, const Vector3& start,
                           sdk::CSPlayer* victim, Matrix3x4* bones) {
    shooter = attacker;
    weapon = active;
    weaponData = active->GetCSWpnData();
    target = victim;
    AddShootPos(start);
    AddScanMatrix(bones);
}

void TraceHitboxScan::Process(sdk::StudioHitbox* box, sdk::StudioHitboxSet* set, TraceHitChance* chance,
                              bool penetration, bool centerOnly) {
    traceFlags = penetration ? 5u : 4u;
    if (!trace.Init(shooter, weapon) || !(box->radius > 0.0f)) return;

    Vector3 origin = positions[0];
    if (positionCount > 1) {
        origin = {};
        for (unsigned i = 0; i < positionCount; ++i) origin = offset(origin, positions[i]);
        origin = scaled(origin, 1.0f / static_cast<float>(positionCount));
    }
    Vector3 samples[3]{}; // Center, then the two capsule endpoints.
    for (unsigned i = 0; i < matrixCount; ++i) {
        Matrix3x4 transform;
        GetHitboxTransform(box, matrices[i], transform);
        auto& capsule = capsules[capsuleCount++];
        capsule = {box->mins.Transform(transform), box->maxs.Transform(transform), box->radius};
        const auto center = offset(capsule.mins, delta(capsule.maxs, capsule.mins), 0.5f);
        samples[0] = offset(samples[0], center);
        samples[1] = offset(samples[1], capsule.mins);
        samples[2] = offset(samples[2], capsule.maxs);
    }
    if (matrixCount > 1) {
        const float inverse = 1.0f / static_cast<float>(matrixCount);
        for (auto& sample : samples) sample = scaled(sample, inverse);
    }

    auto direction = delta(samples[0], origin);
    const float spread = chance->GetSpreadAtDistance(direction.Normalize());
    if (spread > box->radius) spreadTooLarge = true;
    if (spreadTooLarge && chance->IsWeaponMostAccurate()) {
        spreadTooLarge = false;
        centerOnly = true;
    }
    Vector3 right, up;
    direction.Vectors(right, up);
    if (!centerOnly) {
        const float inset = matrixCount <= 1 ? 0.25f : box->radius * 0.25f;
        const float expansion = std::fmax(box->radius - inset - spread, 0.0f);
        if (expansion > 0.0f) {
            if (box->group == 1) {
                const float step = samples[1].z <= samples[2].z ? expansion : -expansion;
                samples[1].z -= step;
                samples[2].z += step;
            } else {
                const float side = delta(samples[2], samples[1]).Dot(right) >= 0.0f ? expansion : -expansion;
                samples[1] = offset(samples[1], right, -side);
                samples[2] = offset(samples[2], right, side);
            }
        }
    }

    const float radiusSqr = box->radius * box->radius;
    const float probeRadius = std::fmax(spread, epsilon);
    const float maxSpread = chance->GetSpreadMaxAtDistance(delta(samples[0], origin).Length());
    const float fraction = (box->radius / probeRadius) * (probeRadius / maxSpread);
    hitChance = std::isnan(fraction) ? 1.0f : std::clamp(fraction, 0.0f, 1.0f);

    const int sampleCount = centerOnly ? 1 : 3;
    for (int i = 0; i < sampleCount; ++i) {
        const auto& sample = samples[i];
        if (capsuleCount > 1) {
            float furthest = 0.0f;
            for (unsigned j = 0; j < capsuleCount; ++j)
                furthest = std::fmax(furthest, DistanceSegmentToSegmentSqr(capsules[j].mins, capsules[j].maxs,
                                                                          positions[0], sample, epsilon));
            if (furthest > radiusSqr) continue;
        }

        Vector3 start = origin;
        if (positionCount > 1) {
            const Vector3 displacement = delta(sample, origin);
            float furthest = 0.0f;
            for (unsigned j = 0; j < positionCount; ++j) {
                const auto end = offset(positions[j], displacement);
                furthest = std::fmax(furthest, DistanceSegmentToSegmentSqr(capsules[0].mins, capsules[0].maxs,
                                                                          positions[j], end, epsilon));
            }
            if (furthest > radiusSqr) start = positions[0];
        }
        const Vector3 end = offset(positions[0], delta(sample, start));
        int group = box->group;
        if (group == 1) {
            auto* boxes = reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
            for (int index : {6, 5, 2}) {
                auto& other = boxes[index];
                Matrix3x4 transform;
                GetHitboxTransform(&other, matrices[0], transform);
                const float distance = DistanceSegmentToSegmentSqr(other.mins.Transform(transform),
                    other.maxs.Transform(transform), start, end, epsilon);
                if (other.radius * other.radius > distance) group = other.group;
            }
        }
        if (trace.Process(start, end, traceFlags)) {
            const float amount = target->TraceAttack(shooter, trace.damage, group);
            if (amount > damage + 1.0f) {
                point = end;
                damage = amount;
                hitGroup = group;
                penetrated = trace.penetrations < 4;
            }
        }
        if (spreadTooLarge) break;
    }

    if (damage >= 1.0f && !spreadTooLarge) {
        edgeDamage = std::numeric_limits<float>::max();
        for (const auto& axis : {right, up}) {
            for (float step : {probeRadius, -probeRadius}) {
                if (trace.Process(positions[0], offset(point, axis, step), traceFlags))
                    edgeDamage = std::fmin(trace.damage, edgeDamage);
            }
        }
        edgeDamage = edgeDamage == std::numeric_limits<float>::max() ? 0.0f :
                     target->TraceAttack(shooter, edgeDamage, hitGroup);
    }
}
}
