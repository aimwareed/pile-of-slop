#include "rage_aimbot.hpp"
#include "common_ui.hpp"
#include "predictionstate.hpp"
#include "replicated_record.hpp"
#include "tracehitboxscan.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include "../csgo-ui-x86/wnd_playerlist.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <limits>

namespace aw::csgo::mod::impl {
namespace {
Vector3 difference(const Vector3& a, const Vector3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
}

void RageAimbot::SortTargetList(LocalPostMove& move, RageTargetEntry* first, RageTargetEntry* last) {
    const int mode = g_menuRageAimbot->selection->GetValue();
    auto* resource = mode == 3 ? sdk::PlayerResource::Get() : nullptr;
    for (auto* entry = first; entry != last; ++entry) {
        auto* player = entry->player;
        switch (mode) {
        case 0:
            entry->score = player->Property<int>(sdk::BasePlayer::__prop_GetHealth)
                         * (-1.0f / g_menuPlayerList->GetTargetPriority(player));
            break;
        case 1:
            entry->score = -difference(player->GetWorldSpaceCenter(), move.eyePosition).LengthSqr()
                         / g_menuPlayerList->GetTargetPriority(player);
            break;
        case 2: {
            int index = player->networkable.vtable->entityIndex(&player->networkable);
            if (lastTarget.IsValid()) {
                const int previous = lastTarget.GetEntryIndex();
                index = index > previous ? index - previous : index + sdk::GlobalVars::Client().maxClients;
            }
            entry->score = -static_cast<float>(index);
            break;
        }
        case 3:
            if (resource) {
                int index = player->networkable.vtable->entityIndex(&player->networkable);
                int kills = resource->Kills(index);
                float ratio = static_cast<float>(kills) / std::max(1, resource->Deaths(index));
                if (kills < 4) ratio = std::min(ratio, 1.0f);
                entry->score = ratio * g_menuPlayerList->GetTargetPriority(player);
            }
            break;
        }
    }
    for (auto* entry = first; entry != last; ++entry)
        if (g_menuPlayerList->IsForceTarget(entry->player)) entry->score = std::numeric_limits<float>::max();
    std::sort(first, last, [](const RageTargetEntry& a, const RageTargetEntry& b) { return a.score > b.score; });
}

bool RageAimbot::CheckMinDamage(LocalPostMove& move, sdk::CSPlayer* target, float damage, float distance) {
    const auto& page = *g_menuRageHitscan;
    const auto group = page.accuracy->effectiveCategory;
    int minimum = static_cast<int>(page.minDamage[group]->GetValue() + 0.5f);
    const int tolerance = static_cast<int>(page.minDamageTolerance[group]->GetValue() + 0.5f);
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(
        move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
    if (const auto* data = weapon ? weapon->GetCSWpnData() : nullptr) {
        if (weapon->GetItemDefinitionIndex() == 31) {
            minimum = 100;
        } else {
            const auto hitbox = page.hitbox->effectiveCategory;
            const int hitGroup = page.headExposed[hitbox]->GetValue() || page.headPriority[hitbox]->GetValue() ? 1 : 3;
            const float atDistance = data->damage * std::pow(data->rangeModifier, distance * 0.002f);
            const float maximum = target->TraceAttack(move.player, atDistance, hitGroup);
            minimum = maximum < 1 ? 1 : std::min(minimum, static_cast<int>(maximum));
        }
    }
    const int dealt = static_cast<int>(damage);
    return dealt >= minimum || dealt >= tolerance + target->Property<int>(sdk::BasePlayer::__prop_GetHealth);
}

ReplicatedRecord* RageAimbot::GetPredictedRecord(LocalPostMove&, sdk::CSPlayer*, ReplicatedEnemyPlayer* enemy) {
    const float interval = sdk::GlobalVars::Client().interval_per_tick;
    const float rate = 1.0f / interval;
    const int limit = static_cast<int>(rate);
    const int ahead = std::min(g_serverState->GetServerTick() - sdk::GetClientState()->serverTick, limit);
    if (enemy->history.Size() < 2) return nullptr;
    auto& newest = enemy->history.FromNewest(0);
    auto& previous = enemy->history.FromNewest(1);
    const int age = g_serverState->GetServerTick() - static_cast<int>(rate * newest.simulationTime + 0.5f);
    const int period = std::max(1, static_cast<int>((newest.simulationTime - previous.simulationTime) / interval + 0.5f));
    if (!g_replicatedState->IsLagCompensationDisabled() &&
        (age >= limit || period >= limit / 2 || difference(newest.origin, previous.origin).LengthSqr() <= 4096.0f))
        return nullptr;
    if (period <= 2) return enemy->PredictRecord(ahead - ahead % period);
    if (period - age >= ahead) return &newest;
    const int ticks = ahead + age;
    return enemy->PredictRecord(ticks - ticks % period);
}

ReplicatedRecord* RageAimbot::GetPriorityRecord(LocalPostMove& move, sdk::CSPlayer* player, ReplicatedEnemyPlayer* enemy) {
    auto& page = *g_menuRageHitscan;
    if (!g_menuRageAimbot->priority->GetValue() || page.IsBodyAimPriority(player) ||
        !page.headPriority[page.hitbox->effectiveCategory]->GetValue()) return nullptr;
    ReplicatedRecord* best = nullptr;
    float bestZ = -1, bestYaw = 0;
    for (auto* record : enemy->history) {
        const auto z = record->matrices[0][enemy->bones.head].Forward().z;
        if (z > 0.5f) {
            if (best && z <= bestZ + 0.1f) continue;
            bestZ = z;
        } else {
            const float bearing = difference(record->origin, move.eyePosition).YawAngle();
            const float yaw = std::fabs(AngleDiff(bearing, record->eyeAngles.yaw));
            if (yaw <= 90 || (best && yaw <= bestYaw + 15)) continue;
            bestYaw = yaw;
        }
        best = record;
    }
    return best;
}

void RageAimbot::FindAutoPeekDestination(sdk::CSPlayer* player, Vector3& destination) {
    const auto origin = player->vtable->getAbsOrigin(player);
    if (player->Property<int>(sdk::BasePlayer::__prop_GetFlags) & 1) {
        destination = origin;
        return;
    }
    auto* hull = player->vtable->getCollideable(player);
    sdk::TraceFilterWorldAndPropsOnly filter;
    destination = sdk::TraceHull(origin, {origin.x, origin.y, origin.z - 2048.0f}, hull->vtable->mins(hull),
                                 hull->vtable->maxs(hull), 0x201400b, &filter).end;
}

void RageAimbot::PreAimHitscan(LocalPostMove&, sdk::WeaponCSBase* weapon) {
    auto& page = *g_menuRageHitscan;
    const auto group = page.accuracy->effectiveCategory;
    float chance = page.hitChance[group]->GetValue();
    if (burstInterval > 0 && burstCount >= 1) chance = page.burstChance[group]->GetValue();
    hitChance.Init(weapon, chance * 0.01f);
}

void RageAimbot::TraceTargetHitboxInternal(LocalPostMove& move, RageTargetInfo& target, ReplicatedRecord* record,
                                           int index, bool& overlap, bool& predictEye) {
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(
        move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
    TraceHitboxScan scan;
    scan.Init(move.player, weapon, move.eyePosition, target.player, record->matrices[0].data());
    auto* set = target.player->GetHitboxes();
    if (!set) return;
    auto* boxes = reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
    auto& box = boxes[index];
    const auto& bone = record->matrices[0][box.bone];
    if (g_menuRageAimbot->GetFOV() < 180.0f) {
        const Vector3 direction = difference(bone.Position(), move.eyePosition).Normalized();
        if (move.input->viewAngles.Forward().Dot(direction) < std::cos(DegToRad(g_menuRageAimbot->GetFOV())))
            return;
    }

    if (overlap) {
        if (record->flags & 1) {
            for (int i = 1; i <= 2; ++i) {
                auto& alternate = record->matrices[i][box.bone];
                if (difference(alternate.Position(), bone.Position()).LengthSqr() > 1.0f ||
                    alternate.Forward().Dot(bone.Forward()) < 0.98f)
                    scan.AddScanMatrix(record->matrices[i].data());
            }
        }
        overlap = scan.matrixCount > 1;
    }
    if (predictEye) {
        const auto& eye = g_predictionState->GetAdjustedEyePosition();
        if (difference(eye, move.eyePosition).LengthSqr() <= 1.0f) predictEye = false;
        else scan.AddShootPos(eye);
    }

    auto& page = *g_menuRageHitscan;
    scan.Process(&box, set, &hitChance, page.autoWall[page.accuracy->effectiveCategory]->GetValue(),
                 (record->flags & 4) != 0);
    if (scan.damage < 1.0f) return;
    const float distance = difference(scan.point, move.eyePosition).Length();
    if (!(target.damage <= scan.damage && CheckMinDamage(move, target.player, scan.damage, distance))) {
        target.result = std::min(target.result, RageTargetResult::InsufficientDamage);
        return;
    }
    if (!move.fired && (scan.spreadTooLarge || !CheckMinDamage(move, target.player, scan.edgeDamage, distance))) {
        target.result = std::min(target.result, RageTargetResult::InsufficientAccuracy);
        return;
    }
    target.result = RageTargetResult::Hit;
    target.record = record;
    target.hitbox = &box;
    target.point = scan.point;
    target.damage = scan.damage;
    target.hitChance = scan.hitChance;
    target.hitGroup = scan.hitGroup;
    target.overlap = overlap;
}

void RageAimbot::TraceTargetHitbox(LocalPostMove& move, RageTargetInfo& target, ReplicatedRecord* record,
                                   int index, bool overlap, bool forceOverlap, bool predictEye) {
    target.replica->UpdateResolveRecord(record);
    if (probing) predictEye = false;
    if (record->flags & 4) overlap = forceOverlap = predictEye = false;
    TraceTargetHitboxInternal(move, target, record, index, overlap, predictEye);
    if (target.result != RageTargetResult::Hit && overlap && !forceOverlap) {
        overlap = false;
        TraceTargetHitboxInternal(move, target, record, index, overlap, predictEye);
    }
}

RageTargetResult RageAimbot::TraceSingleTarget(LocalPostMove& move, sdk::CSPlayer* player,
                                               ReplicatedEnemyPlayer* enemy) {
    auto& history = enemy->history;
    if (!history.count) return RageTargetResult::Miss;
    const bool originalDouble = doubleFire, originalDefensive = defensiveFire, originalHide = hideShots;
    auto restoreMode = [&] {
        doubleFire = originalDouble;
        defensiveFire = originalDefensive;
        hideShots = originalHide;
        PredictFireServerState(move);
    };
    if (!(history.begin() != history.end())) {
        if (doubleFire || defensiveFire) doubleFire = defensiveFire = false;
        else hideShots = !hideShots;
        PredictFireServerState(move);
        if (!(history.begin() != history.end())) restoreMode();
    }

    RageTargetInfo target{RageTargetResult::Miss, player, enemy};
    auto& page = *g_menuRageHitscan;
    const auto hitboxGroup = page.hitbox->effectiveCategory;
    const auto extra = page.extra->effectiveCategory;
    const bool safeEye = page.safePrediction[extra]->GetValue();
    auto traceHead = [&](ReplicatedRecord* record) {
        TraceTargetHitbox(move, target, record, 0, page.IsPreferHeadOverlap(player),
                          page.IsForceHeadOverlap(player), safeEye);
    };
    auto traceBody = [&](ReplicatedRecord* record, int index) {
        TraceTargetHitbox(move, target, record, index, page.preferBody[extra]->GetValue(),
                          page.forceBody[extra]->GetValue(), safeEye);
    };
    auto* record = history.NewestValid();
    if (g_replicatedState->IsLagCompensationDisabled() && g_menuRageAimbot->futureAim->GetValue()) {
        record = GetPredictedRecord(move, player, enemy);
    } else {
        if (page.headPriority[hitboxGroup]->GetValue() ||
            (page.headExposed[hitboxGroup]->GetValue() && !page.IsBodyAimPriority(player))) {
            auto* priority = GetPriorityRecord(move, player, enemy);
            if (priority && priority != record) traceHead(priority);
        }
        if (!record) record = GetPredictedRecord(move, player, enemy);
    }

    if (record && target.result != RageTargetResult::Hit) {
        const auto health = player->Property<int>(sdk::BasePlayer::__prop_GetHealth);
        bool tryLethal = false;
        if (page.bodyLethal[hitboxGroup]->GetValue()) {
            auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(
                move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
            if (const auto* data = weapon->GetCSWpnData())
                tryLethal = player->TraceAttack(move.player, static_cast<float>(data->damage), 3) >= health;
        }
        const bool prioritizeBody = page.IsBodyAimPriority(player) && !page.headPriority[hitboxGroup]->GetValue();
        if (prioritizeBody) {
            traceBody(record, 2);
        } else if (tryLethal) {
            const auto before = target;
            traceBody(record, 2);
            if (target.result != RageTargetResult::Hit || static_cast<int>(target.damage) <= health)
                target = before;
        }
        if (target.result != RageTargetResult::Hit &&
            ((page.headPriority[hitboxGroup]->GetValue() && !page.IsBodyAimPriority(player)) ||
             (page.headExposed[hitboxGroup]->GetValue() && !prioritizeBody)))
            traceHead(record);
        if (target.result > RageTargetResult::InsufficientAccuracy && page.IsBodyAimExposed(player)) {
            if (!prioritizeBody) traceBody(record, 2);
            traceBody(record, 6);
        }
        if (target.result > RageTargetResult::InsufficientAccuracy && page.limbsExposed[hitboxGroup]->GetValue()) {
            for (int index : {9, 10, 15, 17})
                TraceTargetHitbox(move, target, record, index, page.preferLimbs[extra]->GetValue(),
                                  page.forceLimbs[extra]->GetValue(), safeEye);
        }
        if (target.result != RageTargetResult::Hit && g_menuRageAimbot->backtrack->GetValue()) {
            if (auto* oldest = history.OldestValid())
                TraceTargetHitbox(move, target, oldest, page.IsBodyAimPriority(player) ? 2 : 0,
                                  page.IsPreferHeadOverlap(player), page.IsForceHeadOverlap(player), false);
        }
    }
    if (target.result != RageTargetResult::Hit) restoreMode();
    else if (!probing) selectedTarget = target;
    return target.result;
}

RageTargetResult RageAimbot::TraceTargets(LocalPostMove& move) {
    std::array<RageTargetEntry, 64> entries;
    auto* end = entries.data();
    const auto prior = move.fired ? lastTarget : lockedTarget;
    auto asPlayer = [](sdk::BaseEntity* entity) {
        return entity && entity->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(entity) : nullptr;
    };
    auto* entities = sdk::ClientEntityList::Get();
    if (prior.IsValid()) {
        auto* networkable = entities->vtable->getClientNetworkableFromHandle(entities, std::bit_cast<unsigned>(prior));
        if (networkable) {
            auto* unknown = networkable->vtable->getUnknown(networkable);
            auto* player = asPlayer(unknown->vtable->getBaseEntity(unknown));
            if (targeting.IsValidTarget(player, true))
                *end++ = {player, std::numeric_limits<float>::max()};
        }
    }
    auto* firstUnsorted = end;
    for (int i = 1; i <= sdk::GlobalVars::Client().maxClients && end != entries.data() + entries.size(); ++i) {
        auto* player = asPlayer(entities->vtable->getClientEntity(entities, i));
        if (player && player->vtable->getRefEHandle(player) == prior) continue;
        if (targeting.IsValidTarget(player, true)) *end++ = {player, 0.0f};
    }
    if (end != entries.data()) SortTargetList(move, firstUnsorted, end);
    auto best = RageTargetResult::Miss;
    for (auto* entry = entries.data(); entry != end; ++entry) {
        auto* player = entry->player;
        auto* enemy = g_replicatedState->GetEnemyPlayer(player);
        if (!enemy) continue;
        const auto result = TraceSingleTarget(move, player, enemy);
        if (result == RageTargetResult::Hit) {
            if (g_menuRageAimbot->lock->GetValue()) lockedTarget = player->vtable->getRefEHandle(player);
            else lockedTarget.Term();
            if (move.primaryReady) lastTarget = player->vtable->getRefEHandle(player);
            return result;
        }
        best = std::min(best, result);
    }
    return best;
}
}
