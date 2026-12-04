#include "shotlog.hpp"
#include "common_ui.hpp"
#include "eventlog.hpp"
#include "localmove.hpp"
#include "replicated_record.hpp"
#include "../aw-core-x86/format.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/playerinfo.hpp"
#include "../csgo-sdk-x86/playerresource.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <cmath>
#include <limits>

namespace aw {
template<> csgo::mod::ShotAnalysis* ModuleWithFactory<csgo::mod::ShotAnalysis>::CreateModule() {
    return new csgo::mod::impl::ShotAnalysis();
}
}

namespace aw::csgo::mod::impl {
namespace {
Vector3 difference(const Vector3& a, const Vector3& b) {
    return {a.x - b.x, a.y - b.y, a.z - b.z};
}

int entityIndex(sdk::CSPlayer* player) {
    return player->networkable.vtable->entityIndex(&player->networkable);
}

sdk::PlayerInfo playerInfo(int index) {
    sdk::PlayerInfo info{};
    auto* engine = sdk::EngineClient::Get();
    engine->vtable->getPlayerInfo(engine, index, &info);
    g_eventLogs->LimitPlayerInfoName(&info);
    return info;
}
}

ShotAnalysis::ShotAnalysis() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, -1000, CallbackFlags::Default, &ShotAnalysis::OnGameEvent);
    system->RegisterCallback(this, 1000, CallbackFlags::Default, &ShotAnalysis::OnPostNetworkData);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &ShotAnalysis::OnPostDataUpdate);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &ShotAnalysis::OnFinishMove);
}

std::string MsgLogHitbox(int group, bool pad) {
    constexpr const char* groups[] = {
        "generic", "head", "chest", "stomach", "left arm", "right arm", "left leg", "right leg", "neck"
    };
    std::string label = group >= 0 && group < 9 ? groups[group] : "none";
    if (pad && label.size() < 9) label.resize(9, ' ');
    return label;
}

std::string MsgMakeColor(unsigned char red, unsigned char green, unsigned char blue) {
    return {'\xff', '\x02', static_cast<char>(red), static_cast<char>(green), static_cast<char>(blue), '\xff'};
}

std::string MsgMakeColorEnd() {
    return "\xff\x03";
}

std::string MsgMakeColorNumber(gfx::Color color, int value) {
    return MsgMakeColor(color.r, color.g, color.b) + fmt::to_string(value) + MsgMakeColorEnd();
}

std::string MsgMakeColorNumber(gfx::Color color, float value) {
    return MsgMakeColor(color.r, color.g, color.b) + fmt::format("{:.1f}", value) + MsgMakeColorEnd();
}

void ShotAnalysis::LogOtherShot(sdk::GameEvent* event, int attacker, int victim) {
    auto* resources = sdk::PlayerResource::Get();
    if (!resources) return;
    auto* engine = sdk::EngineClient::Get();
    const bool friendly = resources->Team(attacker) == resources->Team(engine->vtable->getLocalPlayer(engine));
    if (!(friendly ? g_menuMiscGeneral->friendlyShots : g_menuMiscGeneral->enemyShots)->GetValue()) return;

    const auto target = playerInfo(victim);
    auto source = playerInfo(attacker);
    const gfx::Color text = friendly ? gfx::Color{36, 200, 48} : gfx::Color{233, 90, 15};
    const gfx::Color accent = friendly ? gfx::Color{42, 222, 55} : gfx::Color{244, 110, 22};
    auto targetLabel = std::string(target.name) + " " + MsgLogHitbox(event->GetInt("hitgroup", 0), false);
    auto message = FormatString("{} did {} damage to {}", source.name,
        MsgMakeColorNumber(accent, event->GetInt("dmg_health", 0)), targetLabel);
    auto details = FormatString("{} hp left", MsgMakeColorNumber(accent, event->GetInt("health", 0)));
    message += FormatString(" ({})", details);
    g_eventLogs->MsgEx(EventLogFont::Default, text, message);
}

void ShotAnalysis::OnFinishMove(LocalFinishMove& move) {
    if (move.isFiring) {
        auto& shot = logs.Next();
        shot = ShotLog{};
        shot.shotOrigin = move.eyePosition;
        shot.direction = move.command->viewAngles.Forward();
        auto* entity = move.player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        if (auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity)) {
            const float inaccuracy = weapon->GetInaccuracy();
            const float spread = weapon->GetSpread(false);
            shot.spread = inaccuracy > spread ? inaccuracy : spread;
        }
        shot.serverTick = g_replicatedState->GetServerTick();
        shot.commandNumber = move.command->commandNumber;
    }
    const int index = move.command->commandNumber & 63;
    origins[index] = move.player->vtable->getAbsOrigin(move.player);
    punches[index] = move.player->Property<Vector3>(sdk::BasePlayer::__prop_GetAimPunchAngle);
}

void ShotAnalysis::OnGameEvent(hk::GameEvent& event) {
    auto* data = event.event;
    const int tick = sdk::GlobalVars::Client().tickcount;
    auto playerFor = [&](const char* field) {
        auto* engine = sdk::EngineClient::Get();
        return engine->vtable->getPlayerForUserID(engine, data->GetInt(field, 0));
    };
    switch (event.nameHash) {
    case 0xe0c1e130u: { // weapon_fire
        const int shooter = playerFor("userid");
        auto* local = sdk::GetLocalPlayer();
        if (!local || shooter != entityIndex(local)) return;
        const unsigned size = logs.Size();
        unsigned best = size;
        int closest = std::numeric_limits<int>::max();
        for (unsigned age = 0; age < size; ++age) {
            auto& shot = logs.FromNewest(age);
            if (shot.fireTick != -1 || shot.processed) continue;
            const int distance = std::abs(shot.serverTick - tick);
            if (best == size || distance < closest) {
                best = age;
                closest = distance;
            }
        }
        if (best == size) return;
        logs.FromNewest(best).fireTick = tick;
        for (unsigned age = best + 1; age < size; ++age) logs.FromNewest(age).processed = true;
        break;
    }
    case 0x65975429u: { // player_hurt
        const int victim = playerFor("userid");
        const int attacker = playerFor("attacker");
        auto* local = sdk::GetLocalPlayer();
        if (!local) return;
        if (attacker != entityIndex(local)) {
            LogOtherShot(data, attacker, victim);
            return;
        }
        for (unsigned age = 0; age < logs.Size(); ++age) {
            auto& shot = logs.FromNewest(age);
            if (shot.fireTick != tick || shot.targetIndex != victim) continue;
            shot.acknowledgedHit = true;
            shot.damage = data->GetInt("dmg_health", 0);
            shot.health = data->GetInt("health", 0);
            shot.hitGroup = data->GetInt("hitgroup", 0);
            break;
        }
        break;
    }
    case 0xd29f9c09u: { // bullet_impact
        auto* local = sdk::GetLocalPlayer();
        if (!local || playerFor("userid") != entityIndex(local)) return;
        for (unsigned age = 0; age < logs.Size(); ++age) {
            auto& shot = logs.FromNewest(age);
            if (shot.fireTick != tick) continue;
            shot.hasImpact = true;
            const Vector3 position{data->GetFloat("x", 0), data->GetFloat("y", 0), data->GetFloat("z", 0)};
            const float distance = difference(position, shot.shotOrigin).LengthSqr();
            if (distance > shot.furthestDistanceSqr) {
                shot.furthestDistanceSqr = distance;
                shot.furthestImpact = position;
                shot.impacts.Next() = position;
            }
            break;
        }
        break;
    }
    }
}

void ShotAnalysis::OnPostDataUpdate(hk::PlayerPostDataUpdate& event) {
    auto* owner = event.networkable->vtable->getUnknown(event.networkable);
    auto* entity = owner->vtable->getBaseEntity(owner);
    if (entity != sdk::GetLocalPlayer()) return;
    networkOrigin = entity->Property<Vector3>(sdk::BaseEntity::__prop_GetOrigin);
    networkPunch = entity->Property<Vector3>(sdk::BasePlayer::__prop_GetAimPunchAngle);
    tickBase = entity->Property<int>(sdk::BasePlayer::__prop_GetTickBase);
    acknowledgedCommand = sdk::GetClientState()->CommandField(sdk::BaseClientState::lastoutgoingcommand + 16);
}

void ShotAnalysis::OnPostNetworkData(hk::PostNetworkDataReceived&) {
    if (auto* local = sdk::GetLocalPlayer()) {
        auto* weapon = local->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        if (weapon) {
            const float time = weapon->Property<float>(sdk::WeaponCSBase::__prop_GetLastShotTime);
            if (lastShotTime != time) {
                lastShotTime = time;
                lastShotServerTick = sdk::GetClientState()->serverTick;
            }
        }
    }
    for (unsigned remaining = logs.Size(); remaining; --remaining) {
        auto& shot = logs.FromNewest(remaining - 1);
        if (shot.processed || shot.fireTick == -1) continue;
        shot.serverShotTick = static_cast<int>(lastShotTime / sdk::GlobalVars::Client().interval_per_tick + 0.5f);
        if (shot.targetIndex != -1) {
            if (auto* player = sdk::GetCSPlayer(shot.targetIndex)) {
                if (auto* enemy = g_replicatedState->GetEnemyPlayer(player)) enemy->OnShotAck(&shot);
            }
        }
        LogLocalShot(&shot);
        shot.processed = true;
    }
}

float ShotAnalysis::ShotDistanceToHitboxes(ShotLog* shot, sdk::StudioHitboxSet* set, Matrix3x4* matrices) {
    const Vector3 dir = difference(shot->furthestImpact, shot->shotOrigin).Normalized();
    const Vector3 end{shot->shotOrigin.x + dir.x * 8192.0f, shot->shotOrigin.y + dir.y * 8192.0f,
                      shot->shotOrigin.z + dir.z * 8192.0f};
    auto* boxes = reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
    float distance = std::numeric_limits<float>::max();
    for (int i = 0; i < set->count; ++i) {
        const auto& box = boxes[i];
        if (box.radius > 0.0f) {
            const auto& bone = matrices[box.bone];
            distance = std::fmin(distance, DistanceSegmentToSegment(shot->shotOrigin, end,
                box.mins.Transform(bone), box.maxs.Transform(bone), std::numeric_limits<float>::epsilon()) - box.radius);
        }
    }
    return distance;
}

void ShotAnalysis::LogLocalShot(ShotLog* shot) {
    if (shot->targetIndex == -1 || !g_menuMisc->IsMasterEnabled()) return;
    const bool hit = shot->acknowledgedHit;
    if (!(hit ? g_menuMiscGeneral->localHits : g_menuMiscGeneral->localMisses)->GetValue()) return;
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    auto* target = sdk::GetCSPlayer(shot->targetIndex);
    if (!target) return;
    auto shooter = playerInfo(entityIndex(local));
    const auto victim = playerInfo(shot->targetIndex);
    g_serverState->GetCommandContext(shot->commandNumber);
    auto targetLabel = std::string(victim.name) + " " + MsgLogHitbox(hit ? shot->hitGroup : shot->hitbox->group, false);
    auto* enemy = g_replicatedState->GetEnemyPlayer(target);
    auto* record = enemy ? enemy->history.FindNoCheck(shot->simulationTime) : nullptr;
    const gfx::Color text = hit ? gfx::Color{36, 200, 48} : gfx::Color{249, 231, 11};
    const gfx::Color accent = hit ? gfx::Color{56, 240, 62} : gfx::Color{252, 240, 33};
    auto number = [&](auto value) { return MsgMakeColorNumber(accent, value); };
    std::string message, details;
    auto separator = [&]() -> const char* { return details.empty() ? "" : ", "; };
    if (hit) {
        message = FormatString("{} did {} damage to {}", shooter.name, number(shot->damage), targetLabel);
        details += FormatString("{}{} hp left", separator(), number(shot->health));
    } else {
        float targetDistance = 0;
        bool centerHit = true, leftHit = true, rightHit = true;
        if (record) {
            if (auto* set = target->GetHitboxes()) {
                centerHit = !(ShotDistanceToHitboxes(shot, set, record->matrices[0].data()) > 1.0f);
                if (record->flags & 1) {
                    leftHit = !(ShotDistanceToHitboxes(shot, set, record->matrices[1].data()) > 0.0f);
                    rightHit = !(ShotDistanceToHitboxes(shot, set, record->matrices[2].data()) > 0.0f);
                }
            }
            Vector3 center = record->origin;
            center.z += (1.0f - record->duckAmount) * 9.0f + 23.0f;
            targetDistance = difference(center, shot->shotOrigin).Length();
        }
        bool withinHistory = false;
        if (enemy) {
            auto& history = enemy->history;
            for (unsigned age = 1; age < history.Size(); ++age) {
                auto& newer = history.FromNewest(age - 1);
                auto& older = history.FromNewest(age);
                if (difference(older.origin, newer.origin).LengthSqr() > 4096.0f) break;
                if (shot->simulationTime >= older.simulationTime) withinHistory = true;
            }
        }
        const int index = acknowledgedCommand & 63;
        const float originError = difference(origins[index], networkOrigin).Length();
        const float recoilError = difference(punches[index], networkPunch).Length();
        message = "Missed " + targetLabel + " due to ";
        if (!target->IsAlive()) {
            message += "death";
        } else if (recoilError > 0.5f) {
            message += "recoil";
            details += FormatString("{}{} recoil", separator(), number(recoilError));
        } else if (originError > 1.0f) {
            message += "prediction";
            details += FormatString("{}{} origin", separator(), number(originError));
        } else if (!centerHit && !(shot->hitChance >= 1.0f)) {
            message += "spread";
        } else if (targetDistance - 32.0f > std::sqrt(shot->furthestDistanceSqr)) {
            message += "occlusion";
            details += FormatString("{}{} awall", separator(), number(shot->predictedDamage));
        } else if (!withinHistory) {
            message += "lagcomp";
        } else {
            message += centerHit && leftHit && rightHit ? "unknown" : "resolver";
        }
    }

    details += FormatString("{}{}% hc", separator(), number(static_cast<int>(shot->hitChance * 100.0f)));
    if (shot->safePoint) details += FormatString("{}sp", separator());
    if (shot->recordTimeDelta != 0.0f) {
        const float interval = sdk::GlobalVars::Client().interval_per_tick;
        if (shot->recordTimeDelta <= 0.0f) {
            const int ticks = -static_cast<int>(0.5f - (1.0f / interval) * shot->recordTimeDelta);
            details += FormatString("{}{} ft", separator(), number(ticks));
        } else {
            const int ticks = static_cast<int>(shot->recordTimeDelta / interval + 0.5f);
            details += FormatString("{}{} bt", separator(), number(ticks));
        }
    }
    if (hit && (shot->damage != shot->predictedDamage || shot->hitGroup != shot->predictedGroup))
        details += FormatString("{}aim {} {}", separator(), number(shot->predictedDamage), MsgLogHitbox(shot->predictedGroup, false));
    if (!details.empty()) message += FormatString(" ({})", details);
    g_eventLogs->MsgEx(EventLogFont::Default, text, message);
}
}
