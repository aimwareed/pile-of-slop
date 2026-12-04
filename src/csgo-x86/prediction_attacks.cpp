#include "predictionstate.hpp"
#include "replicated_record.hpp"
#include "tracebullet.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <algorithm>
#include <limits>

namespace aw::csgo::mod::impl {
namespace {
Vector3 directionBetween(const Vector3& from, const Vector3& to) {
    return {to.x - from.x, to.y - from.y, to.z - from.z};
}
Vector3 offsetPoint(const Vector3& point, const Vector3& direction, float distance) {
    return {point.x + direction.x * distance, point.y + direction.y * distance, point.z + direction.z * distance};
}
sdk::WeaponCSBase* activeWeapon(sdk::CSPlayer* player) {
    auto* active = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    return reinterpret_cast<sdk::WeaponCSBase*>(active);
}
}

void PredictionState::PredictEnemyAttacks(LocalMoveBase& move) {
    if (g_serverState->GetCommandsBurstedThisMove()) return;
    attacks.clear();
    EnemyAttackCheckRequest request;
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(request);
    if (!request.requested) {
        checkedAttacks = false;
        return;
    }
    auto* player = move.player;
    const auto viewOffset = player->ReplicateViewOffset();
    const auto& origin = player->vtable->getAbsOrigin(player);
    const auto& velocity = player->Property<Vector3>(player->__offset_GetAbsVelocity());
    const auto& globals = sdk::GlobalVars::Client();
    const auto predictedOrigin = offsetPoint(origin, velocity, globals.interval_per_tick);
    for (int index = 1; index <= globals.maxClients; ++index) {
        auto* entities = sdk::ClientEntityList::Get();
        auto* entity = entities->vtable->getClientEntity(entities, index);
        if (!entity || !entity->IsA<sdk::CSPlayer>(true)) continue;
        auto* enemy = static_cast<sdk::CSPlayer*>(entity);
        if (!enemy->IsAlive() || enemy->networkable.vtable->isDormant(&enemy->networkable) || !enemy->IsEnemyTo(player))
            continue;
        auto* replicated = g_replicatedState->GetEnemyPlayer(enemy);
        auto* record = replicated ? replicated->history.Newest() : nullptr;
        if (!record) continue;

        Vector3 right, up;
        directionBetween(record->origin, predictedOrigin).Normalized().Vectors(right, up);
        Vector3 eye = record->origin;
        eye.z += 64;
        StaticVector<Vector3, 3> sources;
        for (float side : {-1.0f, 1.0f}) {
            Vector3 end{eye.x + (right.x * 40) * side, eye.y + (right.y * 40) * side, eye.z + (right.z * 40) * side};
            sdk::TraceFilterWorldAndPropsOnly filter;
            sdk::Trace trace;
            sdk::TraceHull(eye, end, {-14,-14,-14}, {14,14,0}, 0x201400b, &filter, &trace);
            sources.values[sources.count++] = trace.end;
        }
        if (record->duckAmount > 0.2f) {
            sources.values[sources.count++] = {record->origin.x, record->origin.y,
                                               (1.0f - record->duckAmount) * 18 + record->origin.z + 46};
        }
        directionBetween(sources.values[0], predictedOrigin).Normalized().Vectors(right, up);
        const Vector3 center{predictedOrigin.x + viewOffset.x, predictedOrigin.y + viewOffset.y, predictedOrigin.z + viewOffset.z};
        const std::array targets{center, offsetPoint(center, right, 16), offsetPoint(center, right, -16)};
        for (const auto& source : sources) {
            TraceBullet bullet;
            if (!bullet.Init(enemy)) continue;
            for (int target = 0; target < static_cast<int>(targets.size()); ++target) {
                if (bullet.Process(source, targets[target], 4) && bullet.damage > 1.0f)
                    attacks.push_back({enemy, bullet.damage, source, target});
            }
        }
    }
    checkedAttacks = true;
}

void PredictionState::PredictFlinchState(LocalMoveBase& move) {
    if (g_serverState->GetCommandsBurstedThisMove()) return;
    auto* player = move.player;
    float lowest = std::numeric_limits<float>::max();
    float largeModifier = 0;
    if (checkedAttacks) {
        for (const auto& attack : attacks) {
            auto* weapon = attack.player ? activeWeapon(attack.player) : nullptr;
            if (!weapon) continue;
            auto* data = weapon->GetCSWpnData();
            const float large = data->flinchVelocityModifierLarge;
            const float modifier = sdk::mp_tagging_scale->SilentGetFloat() *
                                   std::min({large, large - data->flinchVelocityModifierSmall * 0.9f, 0.1f});
            if (modifier < lowest) {
                lowest = modifier;
                largeModifier = large;
            }
        }
    }
    if (lowest == std::numeric_limits<float>::max()) {
        adjustedOrigin = player->vtable->getAbsOrigin(player);
        return;
    }
    auto* weapon = activeWeapon(player);
    const float maxSpeed = weapon ? weapon->GetMaxSpeed() : 250.0f;
    const float floor = std::max(std::min((maxSpeed - 80) * (1.0f / 170), 1.0f) * 0.3f - 0.02f, 0.2f);
    const float scaled = (std::max((maxSpeed - 120) * (1.0f / 130), 0.15f) * 0.8f + 0.08f) * lowest;
    const float limit = std::max(largeModifier, 0.65f);
    const float modifier = limit >= scaled ? std::max(scaled, floor) : limit;
    float stamina = std::min(std::max(originalStamina + (1 - modifier) * 8, 0.0f), sdk::sv_staminamax->SilentGetFloat());
    const int ticks = move.commandNumber - g_serverState->GetCommandsAcknowledged() - 1;
    adjustedOrigin = originalOrigin;
    if (ticks <= 0) return;
    Vector3 direction = directionBetween(originalOrigin, player->vtable->getAbsOrigin(player));
    const float inverse = 1.0f / ticks;
    direction = {direction.x * inverse, direction.y * inverse, direction.z * inverse};
    const float distance = direction.Normalize();
    for (int i = 0; i < ticks; ++i) {
        const float interval = sdk::GlobalVars::Client().interval_per_tick;
        struct SurfaceData { std::byte fields0[80]; float maxSpeedFactor; };
        auto* surface = player->Property<SurfaceData*>(sdk::BasePlayer::m_surfaceData);
        float factor = surface ? surface->maxSpeedFactor : 1.0f;
        if (player->Property<int>(sdk::BasePlayer::__prop_GetFlags) & 1)
            factor *= player->Property<float>(sdk::CSPlayer::__prop_GetVelocityModifier);
        float speed = factor * maxSpeed;
        const float liveStamina = player->Property<float>(sdk::CSPlayer::__prop_GetStamina);
        if (liveStamina > 0) {
            const float scale = std::clamp(1.0f - liveStamina * 0.01f, 0.0f, 1.0f);
            speed *= scale * scale;
        }
        speed = std::min(speed, distance);
        adjustedOrigin.x += (direction.x * speed) * interval;
        adjustedOrigin.y += (direction.y * speed) * interval;
        adjustedOrigin.z += (direction.z * speed) * interval;
        if (stamina > 0) stamina = std::max(stamina - sdk::sv_staminarecoveryrate->SilentGetFloat() * interval, 0.0f);
    }
}
}
