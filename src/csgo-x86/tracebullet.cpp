#include "tracebullet.hpp"
#include "mapentitybreakables.hpp"
#include "replicated_record.hpp"
#include "tracebulletfilter.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/physicssurfaceprops.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace aw::csgo::mod {
namespace {
constexpr unsigned shotMask = 0x600400b, hitboxContents = 0x40000000;
Vector3 offset(const Vector3& p, const Vector3& d, float step) {
    return {p.x + d.x * step, p.y + d.y * step, p.z + d.z * step};
}
Vector3 delta(const Vector3& end, const Vector3& start) { return {end.x - start.x, end.y - start.y, end.z - start.z}; }
}
bool TraceBullet::Init(sdk::CSPlayer* shooter) {
    auto* active = shooter->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    return Init(shooter, reinterpret_cast<sdk::WeaponCSBase*>(active));
}
bool TraceBullet::Init(sdk::CSPlayer* shooter, sdk::WeaponCSBase* active) {
    player = shooter;
    weapon = active;
    weaponData = weapon ? weapon->GetCSWpnData() : nullptr;
    return weapon && weapon->IsHitscan() && weaponData;
}
bool TraceBullet::OnBulletHit(sdk::Trace*) { return false; }
bool TraceBullet::OnBulletExit(sdk::Trace*) { return false; }
bool TraceBullet::OnBulletTravel(float, sdk::Trace*) { return false; }

bool TraceBullet::Process(const Vector3& from, const Vector3& to, unsigned int options) {
    start = from;
    target = to;
    flags = options;
    const auto movement = delta(to, from);
    const float lengthSquared = movement.LengthSqr();
    if (lengthSquared > weaponData->range * weaponData->range) return reachedTarget = false;
    position = start;
    distance = 0;
    damage = static_cast<float>(weaponData->damage);
    penetrations = 4 * (flags & 1);
    const float inverse = 1 / (std::sqrt(lengthSquared) + std::numeric_limits<float>::min());
    direction = {movement.x * inverse, movement.y * inverse, movement.z * inverse};
    return reachedTarget = TraceAccurate();
}

bool TraceBullet::ShouldIgnoreEntity(sdk::HandleEntity* handle) {
    auto* unknown = reinterpret_cast<sdk::ClientUnknown*>(handle);
    auto* entity = unknown->vtable->getBaseEntity(unknown);
    return entity && (entity->IsA<sdk::CSPlayer>(true) || entity->IsA<sdk::WeaponCSBase>(true));
}

void TraceBullet::SetupAttackerHitboxInfo() {
    auto* state = g_replicatedState->GetPlayer(player);
    auto* set = player->GetHitboxes();
    if (!state || !set) {
        attackerCenter.x = std::numeric_limits<float>::max();
        return;
    }
    attackerCenter = offset(player->vtable->getAbsOrigin(player), player->ReplicateViewOffset(), 0.5f);
    const Matrix3x4* matrices;
    if (state->GetType() == ReplicatedType::Local) matrices = static_cast<ReplicatedLocalPlayer*>(state)->predictedBones.data();
    else if (state->GetType() == ReplicatedType::Enemy) {
        auto* record = static_cast<ReplicatedEnemyPlayer*>(state)->history.Newest();
        if (!record) return;
        matrices = record->matrices[0].data();
    } else return;
    const auto* boxes = reinterpret_cast<const sdk::StudioHitbox*>(reinterpret_cast<const char*>(set) + set->hitboxOffset);
    for (int i = 0; i < set->count && hitboxCount < 32; ++i) {
        const auto& box = boxes[i];
        if (box.radius > 0) hitboxes[hitboxCount++] = {box.mins.Transform(matrices[box.bone]), box.maxs.Transform(matrices[box.bone]), box.radius};
    }
}
int TraceBullet::GetPointContents(const Vector3& point, int mask) {
    int result = sdk::GetPointContents(point, mask);
    if (!(mask & hitboxContents) || attackerCenter.x == std::numeric_limits<float>::max() ||
        delta(point, attackerCenter).LengthSqr() >= 60) return result;
    for (int i = 0; i < hitboxCount; ++i) {
        const auto& capsule = hitboxes[i];
        if (std::abs(DistanceToRay(point, capsule.mins, capsule.maxs)) < capsule.radius) return result | hitboxContents;
    }
    return result;
}
void TraceBullet::ClipTraceToTeammates(const sdk::Ray& ray, sdk::Trace* hit, float minDistance, float maxDistance, bool* found, float maxFraction) {
    if (maxFraction < 0 && hit) maxFraction = hit->fraction;
    const auto end = offset(ray.start.xyz, ray.delta.xyz, 1);
    auto* list = sdk::ClientEntityList::Get();
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        auto* entity = list->vtable->getClientEntity(list, i);
        if (!entity || !entity->IsA<sdk::CSPlayer>(true)) continue;
        auto* other = static_cast<sdk::CSPlayer*>(entity);
        if (!other->IsAlive() || other->networkable.vtable->isDormant(&other->networkable) || other == player || player->IsEnemyTo(other)) continue;
        const float separation = DistanceToRay(other->GetWorldSpaceCenter(), ray.start.xyz, end);
        if (separation < minDistance || separation > maxDistance) continue;
        if (found) { *found = true; return; }
        if (hit) {
            sdk::Trace clipped;
            auto* engine = sdk::EngineTrace::Get();
            engine->vtable->clipRayToEntity(engine, ray, shotMask | hitboxContents, other, &clipped);
            if (clipped.fraction < maxFraction) {
                maxFraction = clipped.fraction;
                *hit = clipped;
            }
        }
    }
    if (found) *found = false;
}
bool TraceBullet::TraceAccurate() {
    if (!hitboxesReady) {
        SetupAttackerHitboxInfo();
        hitboxesReady = true;
    }
    TraceBulletFilter filter(reinterpret_cast<sdk::HandleEntity*>(player));
    bool reached = false;
    for (float remaining = weaponData->range - distance; remaining >= 0; remaining = weaponData->range - distance) {
        sdk::Ray ray(position, offset(position, direction, remaining));
        sdk::Trace hit;
        sdk::TraceRay(ray, shotMask, &filter, &hit);
        if (!(flags & 4)) ClipTraceToTeammates(ray, &hit, 0, 60, nullptr, -1);
        if ((flags & 2) && sdk::LineGoesThroughSmoke(position, hit.end, true)) break;
        float segment = hit.fraction * remaining;
        auto towardTarget = delta(target, position);
        reached = direction.Dot(towardTarget) <= 0;
        float toTarget = reached ? 0.0f : towardTarget.Length();
        if (segment > toTarget) {
            hit.end = target;
            hit.fraction = 1;
            reached = true;
        }
        const float step = std::fmin(toTarget, segment);
        distance += step;
        damage *= std::pow(weaponData->rangeModifier, distance * 0.002f);
        if (OnBulletTravel(step, &hit) || reached || (hit.fraction != 1 && OnBulletHit(&hit)) || HandleBulletPenetration(hit)) break;
    }
    return reached;
}

bool TraceBullet::TraceToExit(sdk::Trace& entry, sdk::Trace& exit) {
    int firstContents = 0;
    const Vector3 impact = entry.end;
    for (float step = 4; step <= 92; step += 4) {
        const auto point = offset(impact, direction, step);
        const int contents = GetPointContents(point, shotMask | hitboxContents);
        if (firstContents == 0) firstContents = contents;
        if ((contents & shotMask) && (!(contents & hitboxContents) || firstContents == contents)) continue;
        sdk::Ray ray(point, offset(point, direction, -4));
        TraceBulletFilterHitAll filter;
        sdk::TraceRay(ray, shotMask, &filter, &exit);
        if (sdk::sv_clip_penetration_traces_to_players->SilentGetBool() && !(flags & 4))
            ClipTraceToTeammates(ray, &exit, 0, 60, nullptr, -1);
        if (exit.startSolid && (exit.surface.flags & 0x8000)) {
            sdk::TraceFilterSkipTwoEntities skip(reinterpret_cast<sdk::HandleEntity*>(player), exit.entity);
            sdk::TraceLine(point, impact, shotMask, &skip, &exit);
            if (exit.DidHit() && !exit.startSolid) return true;
        } else if (!exit.DidHit() || exit.startSolid) {
            if (entry.DidHitNonWorldEntity() && g_mapEntityBreakables->IsBreakable(reinterpret_cast<sdk::BaseEntity*>(entry.entity))) {
                exit = entry;
                exit.end = offset(impact, direction, 1);
                return true;
            }
        } else {
            if ((exit.surface.flags & 0x80) &&
                g_mapEntityBreakables->IsBreakable(reinterpret_cast<sdk::BaseEntity*>(exit.entity)) &&
                g_mapEntityBreakables->IsBreakable(reinterpret_cast<sdk::BaseEntity*>(entry.entity))) return true;
            if ((!(exit.surface.flags & 0x80) || (entry.surface.flags & 0x80)) && direction.Dot(exit.plane.normal) <= 1) return true;
        }
    }
    return false;
}

bool TraceBullet::HandleBulletPenetration(sdk::Trace& entry) {
    if (entry.fraction == 1 || distance > 3000 || weaponData->penetration <= 0 || penetrations <= 0) return true;
    sdk::Trace exit{};
    if (!TraceToExit(entry, exit) && !(GetPointContents(offset(entry.end, direction, -0.03125f), shotMask) & shotMask)) return true;
    auto* physics = sdk::IPhysicsSurfaceProps::Get();
    auto* entering = physics->vtable->getSurfaceData(physics, entry.surface.surfaceProps);
    if (entering->penetrationModifier < 0.1f) return true;
    auto* leaving = physics->vtable->getSurfaceData(physics, exit.surface.surfaceProps);
    auto* hitEntity = reinterpret_cast<sdk::BaseEntity*>(entry.entity);
    const auto material = entering->material;
    float modifier, damageFraction = 0.16f;
    if (material == 'G' || material == 'Y') {
        modifier = 3;
        damageFraction = 0.05f;
    } else if ((entry.contents & 8) || (entry.surface.flags & 0x80)) modifier = 1;
    else if (material == 'F' && sdk::ff_damage_reduction_bullets->SilentGetFloat() == 0 &&
             hitEntity && hitEntity->IsA<sdk::CSPlayer>(true) && player->GetTeamNumber() == hitEntity->GetTeamNumber()) {
        modifier = sdk::ff_damage_bullet_penetration->SilentGetFloat();
        if (modifier == 0) return true;
    } else modifier = (leaving->penetrationModifier + entering->penetrationModifier) * 0.5f;
    if (material == leaving->material) {
        if (material == 'W' || material == 'U') modifier = 3;
        if (material == 'L') modifier = 2;
    }
    const float inverse = std::fmax(1.0f / modifier, 0.0f);
    float thickness = delta(exit.end, entry.end).Length();
    const float loss = std::fmax(3.75f / weaponData->penetration, 0.0f) * inverse * 3 + damage * damageFraction
                     + thickness * thickness * inverse * 0.041666668f;
    damage -= std::fmax(loss, 0.0f);
    if (damage < 1) { damage = 0; return true; }
    --penetrations;
    position = exit.end;
    return OnBulletExit(&exit);
}
}
