#include "tracerbullet.hpp"
#include "common_modules.hpp"
#include "csgo_mod_visuals_rsrc_data.hpp"
#include "esp_overlay.hpp"
#include "shotlog.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>

namespace aw {
template<> csgo::mod::EspBulletTracer* ModuleWithFactory<csgo::mod::EspBulletTracer>::CreateModule() {
    return new csgo::mod::impl::EspBulletTracer();
}
}
namespace aw::csgo::mod::impl {
namespace {
Vector3 scaled(const Vector3& v, float f) { return {v.x * f, v.y * f, v.z * f}; }
Vector3 add(const Vector3& a, const Vector3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vector3 subtract(const Vector3& a, const Vector3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
void drawQuad(gfx::RenderList& list, const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d, gfx::Color color) {
    void* data;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex3DFormat, data, 6, sizeof(gfx::Vertex3D));
    auto* vertices = static_cast<gfx::Vertex3D*>(data);
    vertices[0] = {a.x, a.y, a.z, 0, 0, color};
    vertices[1] = {b.x, b.y, b.z, 1, 0, color};
    vertices[2] = {c.x, c.y, c.z, 1, 1, color};
    vertices[3] = vertices[0];
    vertices[4] = vertices[2];
    vertices[5] = {d.x, d.y, d.z, 0, 1, color};
}
}
EspBulletTracer::TracerEntry::TracerEntry(const TracerEntry&) = default;
EspBulletTracer::TracerEntry::~TracerEntry() = default;
EspBulletTracer::EspBulletTracer() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspBulletTracer::OnInit);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspBulletTracer::OnFireGameEvent);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspBulletTracer::OnRender);
}
void EspBulletTracer::OnInit(CommonInit&) {
    beam = g_renderResources->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_beam_png, 3);
    impact = g_renderResources->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_beamhit_png, 3);
}
void EspBulletTracer::DrawBeam(gfx::RenderFrame& frame, const Vector3& start, const Vector3& end, const gfx::Color& color, float width) {
    auto& list = frame.context->GetRenderList();
    list.BindTexture(beam.Get());
    const auto facing = subtract(g_espOverlay->GetViewPosition(), start);
    const auto side = scaled(subtract(end, start).Cross(facing).Normalized(), width);
    drawQuad(list, add(end, side), add(start, side), subtract(start, side), subtract(end, side), color);
}
void EspBulletTracer::DrawBeamHitSide(gfx::RenderFrame& frame, const Vector3& end, const Vector3& normal, const gfx::Color& color, float size) {
    auto& list = frame.context->GetRenderList();
    list.BindTexture(impact.Get());
    Vector3 right, up;
    normal.Vectors(right, up);
    right = scaled(right, size);
    up = scaled(up, size);
    auto a = add(end, right), b = subtract(end, right);
    drawQuad(list, add(a, up), subtract(a, up), subtract(b, up), add(b, up), color);
}
void EspBulletTracer::OnFireGameEvent(hk::GameEvent& event) {
    constexpr unsigned weaponFire = 0xe0c1e130, bulletImpact = 0xd29f9c09;
    if (event.nameHash != weaponFire && !(event.nameHash == bulletImpact && collectImpacts)) return;
    auto* engine = sdk::EngineClient::Get();
    const int index = engine->vtable->getPlayerForUserID(engine, event.event->GetInt("userid", 0));
    auto* list = sdk::ClientEntityList::Get();
    auto* entity = list->vtable->getClientEntity(list, index);
    if (!entity || !entity->IsA<sdk::CSPlayer>(true) || entity->networkable.vtable->isDormant(&entity->networkable)) return;
    auto* player = static_cast<sdk::CSPlayer*>(entity);
    if (event.nameHash == weaponFire) {
        auto& config = *g_menuVisualsWorld;
        const int mode = config.bulletMode->GetValue();
        if (mode == 1) std::erase_if(entries, [player](const auto& e) { return e.player == player; });
        collectImpacts = false;
        if (mode <= 0) return;
        auto* local = sdk::GetLocalPlayer();
        if (!local) return;
        bool own = local->networkable.vtable->entityIndex(&local->networkable) == player->networkable.vtable->entityIndex(&player->networkable);
        bool enemy = !own && local->IsEnemyTo(player);
        const auto& enabled = own ? config.bulletLocal : enemy ? config.bulletEnemy : config.bulletFriendly;
        if (!enabled->GetValue()) return;
        const auto& tint = own ? config.bulletLocalColor : enemy ? config.bulletEnemyColor : config.bulletFriendlyColor;
        collectImpacts = true;
        TracerEntry entry;
        entry.player = player;
        entry.expires = static_cast<float>(GetRealTime() + 2);
        entry.color = tint->GetValue();
        entries.emplace_back(entry);
        return;
    }
    if (entries.empty()) return;
    Vector3 end{event.event->GetFloat("x", 0), event.event->GetFloat("y", 0), event.event->GetFloat("z", 0)};
    auto start = add(player->vtable->getAbsOrigin(player), player->ReplicateViewOffset());
    if ((g_menuRagebot->IsMasterEnabled() || g_menuLegitbot->IsMasterEnabled()) && player == sdk::GetLocalPlayer()) {
        if (auto* shot = g_shotAnalysis->GetLastShot(true)) start = shot->shotOrigin;
        start.z -= 0.03125f;
    }
    auto& paths = entries.back().paths;
    if (!paths.empty()) {
        const auto& previous = paths.back().end;
        if (subtract(end, start).Normalized().Dot(subtract(previous, start).Normalized()) > 0.9999f) start = previous;
    }
    TracerPath path{start, end};
    paths.emplace_back(path);
}
void EspBulletTracer::OnRender(gfx::RenderFrame& frame) {
    std::erase_if(entries, [](const auto& entry) { return entry.expires < GetRealTime(); });
    if (!g_menuVisuals->IsMasterEnabled()) return;
    for (const auto& entry : entries) {
        auto tint = entry.color;
        const float fraction = std::clamp(static_cast<float>((entry.expires - GetRealTime()) * 0.5), 0.0f, 1.0f);
        tint.a = static_cast<unsigned char>(tint.a * fraction);
        for (const auto& path : entry.paths) {
            const auto dir = subtract(path.end, path.start).Normalized();
            DrawBeamHitSide(frame, path.end, dir, tint, 4);
            DrawBeamHitSide(frame, path.end, scaled(dir, -1), tint, 4);
            DrawBeam(frame, path.start, path.end, tint, 4);
        }
    }
}
}
