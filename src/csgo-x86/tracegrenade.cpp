#include "tracegrenade.hpp"
#include "mapentitybreakables.hpp"
#include "replicated_gamestate.hpp"
#include "replicated_player.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/mathlib.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace aw::csgo::mod {
namespace {
const Vector3 grenadeMins{-2, -2, -2}, grenadeMaxs{2, 2, 2};
Vector3 advance(const Vector3& p, const Vector3& v, float step) {
    return {p.x + v.x * step, p.y + v.y * step, p.z + v.z * step};
}
Vector3 scale(const Vector3& v, float f) { return {v.x * f, v.y * f, v.z * f}; }
}

bool TraceGrenade::Init(sdk::BaseCSGrenadeProjectile* entity) {
    projectile = entity;
    player = static_cast<sdk::CSPlayer*>(entity->Property<sdk::BaseHandle>(sdk::BaseGrenade::__prop_GetThrower).Get());
    if (!player) return false;
    weapon = nullptr;
    weaponData = nullptr;
    weaponID = entity->GetWeaponID();
    if (entity->Property<int>(sdk::BaseCSGrenadeProjectile::__prop_GetExplodeEffectTickBegin) > 0 ||
        (entity->IsBaseClass(sdk::SmokeGrenadeProjectile::__table_DT_SmokeGrenadeProjectile, true) &&
         entity->Property<int>(sdk::SmokeGrenadeProjectile::__prop_GetSmokeEffectTickBegin) > 0)) return false;
    broken.clear();
    return true;
}

bool TraceGrenade::Init(sdk::CSPlayer* entity) {
    if (!entity) return false;
    player = entity;
    if (player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) == 10) return false;
    auto* held = reinterpret_cast<sdk::WeaponCSBase*>(player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
    if (!held) return false;
    weaponData = held->GetCSWpnData();
    if (!weaponData || weaponData->type != 9) return false;
    weapon = held;
    weaponID = static_cast<sdk::CSWeaponID>(held->GetItemDefinitionIndex());
    projectile = nullptr;
    broken.clear();
    return true;
}

void TraceGrenade::CalcStartParameters(Vector3& start, Vector3& velocity) {
    if (projectile) {
        start = projectile->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
        velocity = projectile->Property<Vector3>(sdk::BaseGrenade::__prop_GetVelocity);
        return;
    }
    start = advance(player->vtable->getAbsOrigin(player), player->ReplicateViewOffset(), 1);
    player->EstimateAbsVelocity(velocity);
    auto* state = g_replicatedState->GetPlayer(player);
    if (state && state->GetType() == ReplicatedType::Local)
        static_cast<ReplicatedLocalPlayer*>(state)->CalcViewPosition(start);

    EulerAngles angles;
    if (player == sdk::GetLocalPlayer()) {
        auto* engine = sdk::EngineClient::Get();
        engine->vtable->getViewAngles(engine, angles);
    } else {
        angles = player->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles);
    }
    angles.Normalize();
    if (angles.pitch > 90) angles.pitch -= 360;
    else if (angles.pitch < -90) angles.pitch += 360;
    angles.pitch -= (90 - std::abs(angles.pitch)) * 0.11111111f;
    const float strength = reinterpret_cast<sdk::BaseEntity*>(weapon)->Property<float>(sdk::BaseCSGrenade::__prop_GetThrowStrength);
    const float speed = (strength * 0.7f + 0.3f) * std::clamp(weaponData->throwVelocity * 0.9f, 15.0f, 750.0f);
    Vector3 forward;
    angles.Vectors(&forward, nullptr, nullptr);
    auto end = advance(start, forward, 22);
    end.z = start.z + (strength * 12 + forward.z * 22 - 12);
    sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(player), 0);
    const auto hit = sdk::TraceHull(start, end, grenadeMins, grenadeMaxs, 0x208400b, &filter);
    start = advance(hit.end, forward, -6);
    velocity = advance(scale(velocity, 1.25f), forward, speed);
}

void TraceGrenade::PushEntity(const Vector3& velocity, sdk::Trace* hit) {
    auto end = advance(position, velocity, sdk::GlobalVars::Client().interval_per_tick);
    TraceGrenadeFilter filter(this);
    const auto mask = collisionGroup == 1 ? 0x8400bu : 0x4208608bu;
    sdk::TraceHull(position, end, grenadeMins, grenadeMaxs, mask, &filter, hit);
    if (hit->startSolid && (hit->contents & 8))
        sdk::TraceHull(position, end, grenadeMins, grenadeMaxs, mask & ~0x80000u, &filter, hit);
    auto* entity = reinterpret_cast<sdk::BaseEntity*>(hit->entity);
    if (hit->DidHit() && entity && entity->IsA<sdk::CSPlayer>(true)) sdk::TraceLine(position, end, mask, &filter, hit);
    OnTravel(position, hit->end);
    position = hit->end;
}

void TraceGrenade::Process() {
    using ID = sdk::CSWeaponID;
    const auto& globals = sdk::GlobalVars::Client();
    Vector3 velocity;
    CalcStartParameters(position, velocity);
    if (velocity.LengthSqr() > 12250000) velocity = {};
    float nextCheck = 0;
    if (projectile) {
        auto* collision = projectile->vtable->getCollideable(projectile);
        collisionGroup = collision->vtable->getCollisionGroup(collision);
        elapsed = std::clamp(projectile->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime) -
            projectile->Property<float>(sdk::BaseCSGrenadeProjectile::__prop_GetSpawnTime), 0.0f, 100.0f);
        const float interval = static_cast<int>(0.2f / globals.interval_per_tick + 0.5f) * globals.interval_per_tick;
        while (nextCheck < elapsed) nextCheck += interval;
    } else {
        collisionGroup = 13;
        elapsed = 0;
    }
    const bool fire = weaponID == ID::Molotov || weaponID == ID::Incendiary;
    detonationTime = 0;
    if (weaponID == ID::HEGrenade || weaponID == ID::Flashbang) detonationTime = 1.5f;
    if (fire) detonationTime = sdk::molotov_throw_detonate_time->SilentGetFloat();
    const int ticks = static_cast<int>(5.0f / globals.interval_per_tick + 0.5f);
    for (int tick = 0; tick < ticks; ++tick) {
        if (detonationTime != 0 && elapsed >= nextCheck) {
            if (elapsed > detonationTime) break;
            nextCheck = elapsed + 0.2f;
        }
        Vector3 move = velocity;
        velocity.z -= sdk::sv_gravity->SilentGetFloat() * 0.4f * globals.interval_per_tick;
        move.z = (velocity.z + move.z) * 0.5f;
        sdk::Trace hit;
        PushEntity(move, &hit);
        if (hit.allSolid) velocity = {};
        if (hit.fraction != 1) {
            auto* entity = reinterpret_cast<sdk::BaseEntity*>(hit.entity);
            if (entity && g_mapEntityBreakables->IsBreakable(entity)) {
                velocity = scale(velocity, 0.4f);
                broken.insert(entity);
            } else {
                if (weaponID == ID::Snowball) break;
                if (fire && hit.plane.normal.z >= std::cos(DegToRad(sdk::weapon_molotov_maxdetonateslope->SilentGetFloat()))) break;
                OnBounce(hit.end, hit.plane.normal);
                bool hitPlayer = entity && entity->IsA<sdk::CSPlayer>(true);
                if (hitPlayer) collisionGroup = 1;
                Vector3 reflected;
                sdk::PhysicsClipVelocity(velocity, hit.plane.normal, reflected, 2);
                velocity = scale(reflected, hitPlayer ? 0.135f : 0.45f);
                if (hit.plane.normal.z > 0.7f) {
                    const float speedSquared = velocity.LengthSqr();
                    if (speedSquared < 400) break;
                    if (speedSquared > 96000) {
                        const float dot = velocity.Normalized().Dot(hit.plane.normal);
                        if (dot > 0.5f) velocity = scale(velocity, 1.5f - dot);
                    }
                }
                PushEntity(scale(velocity, 1 - hit.fraction), &hit);
            }
        }
        elapsed += globals.interval_per_tick;
    }
    OnExplode(position);
}

float TraceGrenade::CalcDistanceToTarget() {
    float distance = std::numeric_limits<float>::max();
    auto* entities = sdk::ClientEntityList::Get();
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients; ++i) {
        auto* entity = entities->vtable->getClientEntity(entities, i);
        if (!entity || entity->networkable.vtable->isDormant(&entity->networkable)) continue;
        auto* local = sdk::GetLocalPlayer();
        if (local && player == local && entity == local) continue;
        if (!entity->IsA<sdk::CSPlayer>(true)) continue;
        auto* target = static_cast<sdk::CSPlayer*>(entity);
        if (!target->IsAlive() || !((player && target->IsEnemyTo(player)) || (projectile && target->IsEnemyTo(projectile)) ||
            (target == player && target == local))) continue;
        auto* bounds = target->vtable->getCollideable(target);
        const auto& mins = bounds->vtable->mins(bounds);
        const auto& maxs = bounds->vtable->maxs(bounds);
        const auto& origin = target->vtable->getAbsOrigin(target);
        const Vector3 center{origin.x + (maxs.x - mins.x) * 0.5f, origin.y + (maxs.y - mins.y) * 0.5f,
                             origin.z + (maxs.z - mins.z) * 0.5f};
        sdk::TraceFilterWorldAndPropsOnly filter;
        bool visible = false;
        for (auto& end : {center, Vector3{origin.x, origin.y, origin.z + maxs.z}, Vector3{origin.x, origin.y, origin.z + mins.z}}) {
            sdk::Trace hit;
            sdk::TraceLine(position, end, 0x200400b, &filter, &hit);
            if (hit.fraction == 1) visible = true;
        }
        if (visible) {
            Vector3 delta{position.x - center.x, position.y - center.y, position.z - center.z};
            distance = std::fmin(distance, delta.Length());
        }
    }
    return distance;
}

bool TraceGrenadeFilter::ShouldHitEntity(sdk::BaseEntity* entity, int contents) {
    using ShouldHit = bool (__thiscall *)(sdk::TraceFilterSimple*, sdk::BaseEntity*, int);
    return !trace->broken.contains(entity) && static_cast<const ShouldHit*>(simple.vtable)[0](&simple, entity, contents);
}
sdk::TraceType TraceGrenadeFilter::GetTraceType() {
    using GetType = sdk::TraceType (__thiscall *)(sdk::TraceFilterSimple*);
    return static_cast<const GetType*>(simple.vtable)[1](&simple);
}
void TraceGrenade::OnTravel(const Vector3&, const Vector3&) {}
void TraceGrenade::OnBounce(const Vector3&, const Vector3&) {}
void TraceGrenade::OnExplode(const Vector3&) {}
}
