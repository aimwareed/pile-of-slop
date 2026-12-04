#include "legit_aimbot.hpp"
#include "common_ui.hpp"
#include "replicated_record.hpp"
#include "../aw-core-x86/angletype.hpp"
#include "../aw-core-x86/vector2.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace aw::csgo::mod::impl {
extern const std::vector<Vector2> LegitHitchanceTable{{-1, 0}, {1, 0}, {0, -1}, {0, 1}};

namespace {
Vector3 midpoint(const Vector3& a, const Vector3& b) {
    return {(a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f};
}
Vector3 difference(const Vector3& a, const Vector3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}
Vector3 rayEnd(const Vector3& start, const Vector3& direction, float range) {
    return {start.x + direction.x * range, start.y + direction.y * range, start.z + direction.z * range};
}
sdk::StudioHitbox* hitboxes(sdk::StudioHitboxSet* set) {
    return reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
}
}

void LegitAimbot::GetAimPoints(sdk::CSPlayer* player, Vector3* points, int* count, ReplicatedRecord* record) {
    *count = 0;
    auto* set = player->GetHitboxes();
    if (!set) return;
    auto* boxes = hitboxes(set);
    const auto category = g_menuLegitAimbot->hitboxGroup->effectiveCategory;
    const float advance = g_menuLegitAimbot->advance[category]->GetValue();
    const int ceiling = std::max(1, 5 - static_cast<int>((elapsed - aimStartTime) * advance));
    std::array<int, 32> order;
    const int length = std::clamp(set->count, 0, static_cast<int>(order.size()));
    auto end = order.begin() + length;
    std::iota(order.begin(), end, 0);
    auto priority = [&](int index) { return g_menuLegitAimbot->GetHitboxOrderPriority(&boxes[index], index); };

    int nearest = -1;
    float bestDot = -1.0f;
    if (ceiling == 5 && g_menuLegitAimbot->nearest[category]->GetValue()) {
        for (auto it = order.begin(); it != end; ++it) {
            const int index = *it;
            if (!priority(index)) continue;
            const auto origin = record->matrices[0][boxes[index].bone].Position();
            const float dot = difference(origin, eyePosition).Normalized().Dot(viewForward);
            if (dot > bestDot) {
                bestDot = dot;
                nearest = index;
            }
        }
    }
    auto sortPriority = [priority, nearest, ceiling](int index) {
        const int value = index == nearest ? 5 : priority(index);
        return value <= ceiling ? value : 0;
    };
    std::sort(order.begin(), end, [sortPriority](int a, int b) { return sortPriority(a) > sortPriority(b); });
    for (auto it = order.begin(); it != end; ++it) {
        const int index = *it;
        if (!priority(index) && index != nearest) continue;
        const auto& box = boxes[index];
        const auto center = midpoint(box.mins, box.maxs);
        if (g_menuLegitSemirage->resolver->GetValue() && (record->flags & 1)) {
            points[(*count)++] = midpoint(center.Transform(record->matrices[1][box.bone]),
                                          center.Transform(record->matrices[2][box.bone]));
        } else {
            points[(*count)++] = center.Transform(record->matrices[0][box.bone]);
        }
    }
}

bool LegitAimbot::AimAtTarget(sdk::CSPlayer* player, EulerAngles& angles, Vector3& point) {
    if (!targeting.IsValidTarget(player, true)) return false;
    auto* replica = g_replicatedState->GetPlayer(player->IsA<sdk::CSPlayer>(true) ? player : nullptr);
    if (!replica || replica->GetType() != ReplicatedType::Enemy) return false;
    auto& history = static_cast<ReplicatedEnemyPlayer*>(replica)->history;
    auto* selected = history.NewestValid();
    if (!selected) return false;
    const float newestTime = selected->simulationTime;
    float bestDot = -1.0f;
    for (auto* candidate : history) {
        if (newestTime - candidate->simulationTime > GetBacktrackingTime()) continue;
        // The dot product reads the selected record, then the assignment takes the candidate.
        auto head = selected->origin;
        head.z += 64.0f;
        const float dot = difference(head, move->eyePosition).Normalized().Dot(viewForward);
        if (dot > bestDot) {
            selected = candidate;
            bestDot = dot;
        }
    }

    std::array<Vector3, 32> points;
    int count = static_cast<int>(points.size());
    GetAimPoints(player, points.data(), &count, selected);
    for (int i = 0; i < count; ++i) {
        point = points[i];
        const auto category = g_menuLegitWeapon->visibility->effectiveCategory;
        unsigned flags = g_menuLegitWeapon->autoWall[category]->GetValue() ? 1u : 0u;
        if (!g_menuLegitWeapon->throughSmoke[category]->GetValue()) flags |= 2;
        if (!trace.Process(eyePosition, point, flags)) continue;
        SimpleRandomBase<SimpleRandomBase32> random(static_cast<int>(elapsed + elapsed));
        const auto aiming = g_menuLegitWeapon->aiming->effectiveCategory;
        const float amount = g_menuLegitWeapon->randomize[aiming]->GetValue();
        point.x += random.Float(-amount, amount);
        point.y += random.Float(-amount, amount);
        point.z += random.Float(-amount, amount);
        angles = difference(point, eyePosition).Angles();
        return true;
    }
    return false;
}

bool LegitAimbot::GetTargetDirection(EulerAngles& angles) {
    const float pitch = viewAngles.pitch + recoilAngles.pitch;
    const float yaw = viewAngles.yaw + recoilAngles.yaw;
    auto playerAt = [](int index) -> sdk::CSPlayer* {
        auto* entities = sdk::ClientEntityList::Get();
        auto* entity = entities->vtable->getClientEntity(entities, index);
        return entity && entity->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(entity) : nullptr;
    };
    auto angleDistance = [&] {
        const float dp = AngleDiff(angles.pitch, pitch), dy = AngleDiff(angles.yaw, yaw);
        return std::sqrt(dp * dp + dy * dy);
    };
    auto fieldOfView = [&](const Vector3& point) {
        return g_menuLegitWeapon->GetMaxFOV() * (1000.0f / difference(point, eyePosition).Length());
    };

    Vector3 point;
    if (targetIndex != -1) {
        auto* player = playerAt(targetIndex);
        if (player && targeting.IsValidTarget(player, true) && AimAtTarget(player, angles, point)) {
            const auto category = g_menuLegitWeapon->target->effectiveCategory;
            if (!g_menuLegitWeapon->nonSticky[category]->GetValue() || fieldOfView(point) > angleDistance())
                return true;
        }
        targetIndex = -1;
        const auto category = g_menuLegitWeapon->target->effectiveCategory;
        switchTime = elapsed + g_menuLegitWeapon->switchDelay[category]->GetValue() * 0.001f;
    }
    if (switchTime > elapsed) return false;
    float bestDistance = 100.0f;
    sdk::CSPlayer* best = nullptr;
    EulerAngles bestAngles;
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* player = playerAt(index);
        if (!player || !targeting.IsValidTarget(player, true) || !AimAtTarget(player, angles, point)) continue;
        const float limit = fieldOfView(point);
        const float distance = angleDistance();
        if (distance <= limit && distance < bestDistance) {
            bestDistance = distance;
            bestAngles = angles;
            best = player;
        }
    }
    if (!best) return false;
    targetIndex = best->networkable.vtable->entityIndex(&best->networkable);
    angles = bestAngles;
    return true;
}

bool LegitAimbot::ScanPlayerHitbox(const Vector3& start, const Vector3& direction, sdk::StudioHitbox* box,
                                   Matrix3x4& transform, float spreadScale) {
    const float range = hitscanWeapon->GetCSWpnData()->range;
    auto clip = [&](const Vector3& end, sdk::Trace& result) {
        result.fraction = 1.0f;
        result.startSolid = false;
        return sdk::ClipRayToHitbox(sdk::Ray(start, end), box, transform, result) >= 0;
    };
    sdk::Trace center;
    if (!clip(rayEnd(start, direction, range), center)) return false;
    if (spreadScale > 0) {
        const float spread = hitscanWeapon->GetSpread(false);
        const float radius = std::max(hitscanWeapon->GetInaccuracy(), spread) * spreadScale;
        Vector3 right, up;
        direction.Vectors(right, up);
        for (const auto& sample : LegitHitchanceTable) {
            const float x = radius * sample.x, y = radius * sample.y;
            Vector3 offset{up.x * y + right.x * x + direction.x,
                           up.y * y + right.y * x + direction.y,
                           up.z * y + right.z * x + direction.z};
            sdk::Trace side;
            if (!clip(rayEnd(start, offset, range + 16.0f), side)) return false;
        }
    }
    TraceBullet path;
    if (!path.Init(move->player)) return false;
    const auto category = g_menuLegitWeapon->visibility->effectiveCategory;
    unsigned flags = g_menuLegitWeapon->autoWall[category]->GetValue() ? 1u : 0u;
    if (!g_menuLegitWeapon->throughSmoke[category]->GetValue()) flags |= 2;
    return path.Process(start, center.end, flags);
}

int LegitAimbot::ScanPlayerHitboxes(const Vector3& start, const Vector3& direction, float spreadScale, bool selectedOnly) {
    const auto end = rayEnd(start, direction, hitscanWeapon->GetCSWpnData()->range);
    for (const auto& entry : g_replicatedState->GetAllPlayers()) {
        auto* replica = entry.second.get();
        auto* player = static_cast<sdk::CSPlayer*>(replica->handle.Get());
        if (!targeting.IsValidTarget(player, true) || replica->GetType() != ReplicatedType::Enemy) continue;
        auto* enemy = static_cast<ReplicatedEnemyPlayer*>(replica);
        const auto* latest = enemy->history.NewestValid();
        if (!latest) continue;
        auto* set = player->GetHitboxes();
        if (!set) continue;
        auto* boxes = hitboxes(set);
        Vector3 previous{100000, 100000, 100000};
        for (auto* record : enemy->history) {
            if (latest->simulationTime - record->simulationTime > GetBacktrackingTime()) continue;
            if (difference(previous, record->origin).LengthSqr() <= 16.0f) continue;
            previous = record->origin;
            const Vector3 center{previous.x, previous.y, previous.z + 36};
            if (!(std::fabs(DistanceToRay(center, start, end)) < 60.0f)) continue;

            std::array<int, 64> indices;
            int count = set->count;
            if (selectedOnly) {
                count = static_cast<int>(indices.size());
                g_menuLegitTriggerbot->GetScanHitboxes(set, indices.data(), &count);
            }
            for (int i = 0; i < count; ++i) {
                auto& box = boxes[selectedOnly ? indices[i] : i];
                if (ScanPlayerHitbox(start, direction, &box, record->matrices[0][box.bone], spreadScale)) {
                    hitPlayer = enemy;
                    return g_replicatedState->GetTickCountForSimulationTime(record->simulationTime);
                }
            }
        }
    }
    return -1;
}

bool LegitAimbot::IsEnemyAiming(float* side) {
    const auto eye = eyePosition;
    const auto forward = EulerAngles{0, viewAngles.yaw, 0}.Forward();
    for (int index = 1; index <= sdk::GlobalVars::Client().maxClients; ++index) {
        auto* entities = sdk::ClientEntityList::Get();
        auto* entity = entities->vtable->getClientEntity(entities, index);
        auto* player = entity && entity->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(entity) : nullptr;
        if (!targeting.IsValidTarget(player, true)) continue;
        const auto direction = player->Property<EulerAngles>(sdk::CSPlayer::__prop_GetEyeAngles).Forward();
        const auto& origin = player->vtable->getAbsOrigin(player);
        const auto& offset = player->Property<Vector3>(sdk::BasePlayer::__prop_GetViewOffset);
        const Vector3 start{origin.x + offset.x, origin.y + offset.y, origin.z + offset.z};
        auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(
            player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
        const auto* data = weapon ? weapon->GetCSWpnData() : nullptr;
        if (!data || data->type < 1 || data->type > 6 || !(data->range > 0)) continue;
        sdk::TraceFilterWorldAndPropsOnly filter;
        sdk::Trace result;
        sdk::TraceRay(sdk::Ray(start, rayEnd(start, direction, data->range)), 0x46004003, &filter, &result);
        Vector3 closest;
        const float distance = DistanceToRay(eye, start, result.end, nullptr, &closest);
        if (distance >= 0 && distance <= 32.0f) {
            if (side) *side = (eye.y - closest.y) * forward.x - (eye.x - closest.x) * forward.y;
            return true;
        }
    }
    return false;
}
}
