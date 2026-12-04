#include "replicated_record.hpp"
#include "common_modules.hpp"
#include "legit_aimbot.hpp"
#include "draw_chams_model.hpp"
#include "tracehitchance.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-sdk-x86/debugoverlay.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/studio_override.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/vis_chams_builder.hpp"
#include <cmath>

namespace aw::csgo::mod {
ModelChams* g_modelChams;
namespace impl {
namespace {
sdk::CSPlayer* drawnPlayer(const hk::DrawModel& event) {
    auto* renderable = event.info->clientEntity;
    if (!renderable) return nullptr;
    auto* unknown = renderable->vtable->getUnknown(renderable);
    auto* entity = unknown->vtable->getBaseEntity(unknown);
    return entity && entity->IsA<sdk::CSPlayer>(true) ? static_cast<sdk::CSPlayer*>(entity) : nullptr;
}
bool setupHitboxBones(sdk::CSPlayer* player, Matrix3x4* output) {
    const float time = player->Property<float>(sdk::BaseEntity::__prop_GetSimulationTime);
    sdk::SetGlobalTime clock(time, sdk::GlobalVars::Client().interval_per_tick);
    return player->renderable.vtable->setupBones(&player->renderable, output, 256, 0x100, time);
}
float distanceSquared(const Vector3& a, const Vector3& b) {
    return Vector3{a.x - b.x, a.y - b.y, a.z - b.z}.LengthSqr();
}
}
void ReplicatedGameState::DrawClientHitboxes(sdk::CSPlayer* player, float duration, sdk::Color color, Matrix3x4* bones) {
    alignas(16) std::array<Matrix3x4, 256> scratch;
    if (!bones) {
        if (!setupHitboxBones(player, scratch.data())) return;
        bones = scratch.data();
    }
    auto* set = player->GetHitboxes();
    if (!set) return;
    auto* boxes = reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
    for (int i = 0; i < set->count; ++i) {
        const auto& box = boxes[i];
        const auto& bone = bones[box.bone];
        auto* overlay = sdk::DebugOverlay::Get();
        if (box.radius > 0) {
            overlay->vtable->addCapsule(overlay, box.mins.Transform(bone), box.maxs.Transform(bone), box.radius,
                                        color.r, color.g, color.b, 255, duration, true, true);
        } else {
            const auto rotated = bone.Multiply(Matrix3x4(box.rotation, {}));
            overlay->vtable->addBox(overlay, rotated.Position(), box.mins, box.maxs, rotated.Angles(),
                                    color.r, color.g, color.b, 0, duration);
        }
    }
}
void ReplicatedGameState::DrawSkeleton(sdk::CSPlayer* player, float duration, sdk::Color color, Matrix3x4* bones) {
    alignas(16) std::array<Matrix3x4, 256> scratch;
    if (!bones) {
        if (!setupHitboxBones(player, scratch.data())) return;
        bones = scratch.data();
    }
    auto* header = player->GetStudioHdr();
    if (!header) return;
    for (int i = 0; i < header->boneCount; ++i) {
        const auto& bone = header->Bones()[i];
        if (!(bone.flags & 0x100) || bone.parent == -1) continue;
        auto* overlay = sdk::DebugOverlay::Get();
        overlay->vtable->addLine(overlay, bones[i].Position(), bones[bone.parent].Position(),
                                 color.r, color.g, color.b, true, duration);
    }
}
void ReplicatedGameState::OnPreDrawModel(hk::DrawModel& event) {
    if (!g_modelChams->IsRenderingAllowed(&event)) return;
    auto* player = drawnPlayer(event);
    if (player && g_menuVisualsChams->backtrack->IsEnabled()) OnDrawModel_Backtrack(event, player);
}
void ReplicatedGameState::OnPostDrawModel(hk::DrawModel& event) {
    if (!g_modelChams->IsRenderingAllowed(&event)) return;
    auto* player = drawnPlayer(event);
    if (player && (g_menuVisualsChams->ghost->IsEnabled() || g_commonLua->GetDrawModelCallbacks(false, false, true, false)))
        OnDrawModel_Ghost(event, player);
}
void ReplicatedGameState::OnDrawModel_Backtrack(hk::DrawModel& event, sdk::CSPlayer* player) {
    auto* enemy = GetEnemyPlayer(player);
    if (!enemy) return;
    if (g_ragebot->IsActive(nullptr) && g_ragebot->GetFireTickBase() != -1) {
        SetTickBase(g_ragebot->GetFireTickBase());
        SetServerTick(g_ragebot->GetFireServerTick());
    }
    if (!enemy->history.count) return;
    auto* newest = enemy->history.NewestValid();
    auto* oldest = enemy->history.OldestValid();
    if (g_legitbot->IsActive()) {
        const float window = g_legitbot->GetBacktrackingTime();
        for (auto* record : enemy->history) {
            if (newest->simulationTime - window > record->simulationTime) break;
            oldest = record;
        }
    }
    if (!oldest || !newest || distanceSquared(newest->origin, oldest->origin) <= 16 || !(oldest->flags & 2)) return;
    sdk::StudioOverrideMaterial material(nullptr);
    DrawChamsModel draw(event);
    draw.bones = oldest->matrices[3].data();
    draw.type = 1;
    draw.settings = g_menuVisualsChams->backtrack.get();
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(draw);
}
void ReplicatedGameState::OnDrawModel_Ghost(hk::DrawModel& event, sdk::CSPlayer* player) {
    auto* entry = GetPlayer(player);
    if (!entry || entry->GetType() != ReplicatedType::Local) return;
    auto* local = static_cast<ReplicatedLocalPlayer*>(entry);
    const float distance = distanceSquared(player->vtable->getAbsOrigin(player), local->transmittedOrigin);
    if (distance < 64) {
        auto* head = player->GetHitboxByGroup(1);
        auto* stomach = player->GetHitboxByGroup(3);
        auto moved = [&](int i) {
            return distanceSquared(local->transmittedBones[i].Position(), local->predictedBones[i].Position()) >= 4;
        };
        if (head && stomach && !moved(head->bone) && !moved(stomach->bone)) return;
    }
    if (g_menuVisualsWorld->smoothGhost->GetValue() || distance < 64)
        local->SetupFakeBones(local->transmittedBones.data());
    sdk::StudioOverrideMaterial material(nullptr);
    DrawChamsModel draw(event);
    draw.bones = local->transmittedBones.data();
    draw.type = 2;
    static_cast<ModuleSystem*>(mgr)->RunCallbacks(draw);
}
void ReplicatedGameState::OnPostViewDrawScene(hk::PostViewDrawScene&) {
    auto* engine = sdk::EngineClient::Get();
    if (!engine->vtable->isInGame(engine)) {
        shots.clear();
        return;
    }
    auto& globals = sdk::GlobalVars::Client();
    if (drawnFrame == globals.framecount) return;
    drawnFrame = globals.framecount;
    if (!g_modelChams->IsRenderingAllowed(nullptr)) return;
    auto* studio = sdk::StudioRender::Get();
    auto* cache = sdk::MDLCache::Get();
    sdk::StudioDrawInfo info{};
    for (auto& color : info.lighting.ambient) color = {0.15f, 0.15f, 0.15f};
    for (auto it = shots.begin(); it != shots.end();) {
        const float age = globals.realtime - it->realtime;
        if (std::fabs(age) >= 3) {
            it = shots.erase(it);
            continue;
        }
        info.header = cache->vtable->getStudioHdr(cache, it->modelHandle);
        info.hardware = cache->vtable->getHardwareData(cache, it->modelHandle);
        sdk::StudioOverrideMaterial material(nullptr);
        const float white[]{1, 1, 1};
        studio->vtable->setColorModulation(studio, white);
        studio->vtable->setAlphaModulation(studio, std::clamp(1.0f - age * (1.0f / 3), 0.0f, 1.0f));
        const Vector3 origin{};
        hk::DrawModelVars vars{nullptr, &info, it->matrices.data(), 0, 0, &origin, 0, true};
        DrawChamsModel draw(vars);
        draw.original = nullptr;
        draw.type = 3;
        draw.settings = g_menuVisualsChams->onShot.get();
        static_cast<ModuleSystem*>(mgr)->RunCallbacks(draw);
        ++it;
    }
}
}
}
