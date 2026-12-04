#include "traceknifeattack.hpp"
#include "aimbot_base.hpp"
#include "localmove.hpp"
#include "replicated_record.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/enginetrace.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"

namespace aw::csgo::mod {
const Vector3 TraceKnifeAttack::HULL_MINS{-16, -16, -18};
const Vector3 TraceKnifeAttack::HULL_MAXS{16, 16, 18};

namespace {
void playerBounds(sdk::CSPlayer* target, const Vector3& origin, Vector3& mins, Vector3& maxs) {
    auto* collision = target->vtable->getCollideable(target);
    const auto& low = collision->vtable->mins(collision);
    mins = {origin.x + low.x, origin.y + low.y, origin.z + low.z};
    const auto& high = collision->vtable->maxs(collision);
    maxs = {origin.x + high.x, origin.y + high.y, origin.z + high.z};
}
}

bool TraceKnifeAttack::Init(AimbotBase* base, LocalPostMove& move) {
    aim = base;
    player = move.player;
    weapon = reinterpret_cast<sdk::WeaponCSBase*>(
        player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
    if (!weapon || !weapon->IsKnife()) return false;
    eyePosition = move.eyePosition;
    return true;
}

int TraceKnifeAttack::CalcDamage(bool secondary, bool behind) {
    float base;
    if (secondary) base = behind ? 180.0f : 65.0f;
    else if (behind) base = 90.0f;
    else {
        const auto nextAttack = reinterpret_cast<sdk::BaseEntity*>(weapon)->Property<float>(
            sdk::BaseCombatWeapon::__prop_GetNextPrimaryAttack);
        base = sdk::GlobalVars::Client().curtime > nextAttack + 0.4f ? 40.0f : 25.0f;
    }
    float damage = sdk::knife_damage_scale->SilentGetFloat() * 0.01f * base;
    if (player->Property<bool>(sdk::CSPlayer::__prop_IsPlayerGhost)) damage = 250.0f;
    return static_cast<int>(hitPlayer->TraceAttack(player, damage, 0));
}

TraceKnifeResult TraceKnifeAttack::TraceKnife(sdk::CSPlayer* target, const Vector3& direction,
                                               bool secondary, ReplicatedRecord* record) {
    constexpr unsigned contents = 0x200400b;
    const float range = secondary ? 32.0f : 48.0f;
    const Vector3 end{eyePosition.x + direction.x * range, eyePosition.y + direction.y * range,
                      eyePosition.z + direction.z * range};
    if (record) {
        sdk::TraceFilterWorldAndPropsOnly filter;
        const auto world = sdk::TraceHull(eyePosition, end, HULL_MINS, HULL_MAXS, contents, &filter);
        const Vector3 clipped{eyePosition.x + (end.x - eyePosition.x) * world.fraction,
                              eyePosition.y + (end.y - eyePosition.y) * world.fraction,
                              eyePosition.z + (end.z - eyePosition.z) * world.fraction};
        Vector3 mins, maxs;
        playerBounds(target, record->origin, mins, maxs);
        mins = {mins.x - HULL_MAXS.x, mins.y - HULL_MAXS.y, mins.z - HULL_MAXS.z};
        maxs = {maxs.x - HULL_MINS.x, maxs.y - HULL_MINS.y, maxs.z - HULL_MINS.z};
        if (!IsLineIntersectingAABB(eyePosition, clipped, mins, maxs)) return TraceKnifeResult::Miss;
    } else {
        sdk::TraceFilterSimple filter(reinterpret_cast<sdk::HandleEntity*>(player), 0);
        const auto trace = sdk::TraceHull(eyePosition, end, HULL_MINS, HULL_MAXS, contents, filter.GetBase());
        if (!trace.DidHit() || trace.entity != reinterpret_cast<sdk::HandleEntity*>(target))
            return TraceKnifeResult::Miss;
    }

    hitPlayer = target;
    const Vector3& origin = record ? record->origin : target->vtable->getAbsOrigin(target);
    const Vector3& angles = record ? record->fields49188 : target->vtable->getAbsAngles(target);
    const auto forward = EulerAngles{angles.x, angles.y, angles.z}.Forward();
    const auto& attackerOrigin = player->vtable->getAbsOrigin(player);
    const auto towards = Vector3{origin.x - attackerOrigin.x, origin.y - attackerOrigin.y, 0}.Normalized();
    return towards.x * forward.x + towards.y * forward.y > 0.475f ? TraceKnifeResult::Back : TraceKnifeResult::Front;
}

TraceKnifeResult TraceKnifeAttack::SwingPlayer(EulerAngles& angles, sdk::CSPlayer* target,
                                               ui::RageKnifebotMode mode, ReplicatedRecord* record) {
    const auto& origin = record ? record->origin : target->vtable->getAbsOrigin(target);
    Vector3 mins, maxs, closest;
    playerBounds(target, origin, mins, maxs);
    CalcClosestPointOnAABB(mins, maxs, eyePosition, closest);
    const auto direction = Vector3{closest.x - eyePosition.x, closest.y - eyePosition.y,
                                   closest.z - eyePosition.z}.Normalized();
    const auto slash = TraceKnife(target, direction, false, record);
    TraceKnife(target, direction, true, record);
    if (slash != TraceKnifeResult::Miss) {
        const int health = target->Property<int>(sdk::BasePlayer::__prop_GetHealth);
        const bool behind = slash == TraceKnifeResult::Back;
        bool primary;
        switch (mode) {
        case ui::RageKnifebotMode::OnlyBackstab: primary = behind && CalcDamage(false, true) >= health; break;
        case ui::RageKnifebotMode::QuickStab: primary = !behind && health > 55; break;
        default: primary = CalcDamage(false, behind) >= health; break;
        }
        if (primary) {
            angles = direction.Angles();
            return TraceKnifeResult::Primary;
        }
    }
    const auto stab = TraceKnife(target, direction, true, record);
    if (stab == TraceKnifeResult::Miss ||
        (mode == ui::RageKnifebotMode::OnlyBackstab && stab != TraceKnifeResult::Back))
        return TraceKnifeResult::Miss;
    angles = direction.Angles();
    return TraceKnifeResult::Secondary;
}

void TraceKnifeAttack::SwingAnyPlayer(sdk::UserCmd* command, float historySeconds) {
    const auto direction = command->viewAngles.Forward();
    for (const auto& entry : g_replicatedState->GetAllPlayers()) {
        if (entry.second->GetType() != ReplicatedType::Enemy) continue;
        auto& enemy = static_cast<ReplicatedEnemyPlayer&>(*entry.second);
        auto* target = static_cast<sdk::CSPlayer*>(enemy.handle.Get());
        if (!aim->IsValidTarget(target, true)) continue;
        auto* newest = enemy.history.Newest();
        if (!newest) continue;
        auto* oldest = newest;
        for (auto* record : enemy.history) {
            if (newest->simulationTime - record->simulationTime > historySeconds) break;
            oldest = record;
        }
        ReplicatedRecord* candidates[]{newest, oldest};
        const int count = newest == oldest ? 1 : 2;
        for (int i = 0; i < count; ++i) {
            auto* record = candidates[i];
            const auto stab = TraceKnife(target, direction, true, record);
            const auto slash = TraceKnife(target, direction, false, record);
            int button;
            if (stab == TraceKnifeResult::Back) button = 0x800;
            else if (slash == TraceKnifeResult::Front && hitPlayer->Property<int>(sdk::BasePlayer::__prop_GetHealth) > 55)
                button = 1;
            else if (slash == TraceKnifeResult::Front && stab != TraceKnifeResult::Miss) button = 0x800;
            else continue;
            command->buttons |= button;
            command->tickCount = g_replicatedState->GetTickCountForSimulationTime(record->simulationTime);
        }
    }
}
}
