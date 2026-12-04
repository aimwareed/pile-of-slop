#include "esp_inferno.hpp"
#include "common_modules.hpp"
#include "csgo_mod_visuals_rsrc_data.hpp"
#include "esp_entity_base.hpp"
#include "esp_overlay.hpp"
#include "weaponiconatlas.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../csgo-hk-x86/replication_events.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/inferno.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace aw {
template<> csgo::mod::EspInferno* ModuleWithFactory<csgo::mod::EspInferno>::CreateModule() {
    return new csgo::mod::impl::EspInferno();
}
}
namespace aw::csgo::mod::impl {
EspInferno::EspInferno() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspInferno::OnInit);
    system->RegisterCallback(this, -2000, CallbackFlags::Default, &EspInferno::OnEspDraw);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspInferno::OnAddEntity);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &EspInferno::OnRemoveEntity);
}
EspInferno::~EspInferno() = default;
void EspInferno::OnInit(CommonInit&) {
    arrow = g_renderResources->LoadTexture(&rsrc::csgo_mod_visuals_rsrc_arrow_png, 4);
}
void EspInferno::OnAddEntity(hk::OnAddEntityCallback& event) {
    auto& globals = sdk::GlobalVars::Client();
    auto& net = event.entity->networkable;
    spawnTimes[net.vtable->entityIndex(&net)] = globals.tickcount * globals.interval_per_tick;
}
void EspInferno::OnRemoveEntity(hk::OnRemoveEntityCallback& event) {
    auto& net = event.entity->networkable;
    spawnTimes.erase(net.vtable->entityIndex(&net));
}
void EspInferno::OnEspDraw(EspDraw& event) {
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    for (auto* fire : *event.infernos) {
        auto* owner = fire->Property<sdk::BaseHandle>(sdk::BaseEntity::__prop_GetOwnerEntity).Get();
        bool warn = true;
        auto* enabled = g_menuVisualsWorld->fireEnemy.get();
        if (owner && !local->IsEnemyTo(owner)) {
            warn = owner == local;
            enabled = warn ? g_menuVisualsWorld->fireLocal.get() : g_menuVisualsWorld->fireFriendly.get();
        }
        if (!enabled->GetValue()) continue;
        DrawTriangles(event.context, fire, warn ? gfx::Color{253,40,7,127} : gfx::Color{3,130,233,127});
        if (warn) DrawWarning(event.context, fire, fire->vtable->getAbsOrigin(fire));
    }
}
void EspInferno::DrawTriangles(gfx::RenderContext* context, sdk::Inferno* fire, gfx::Color color) {
    const int count = fire->Property<int>(sdk::Inferno::__prop_GetFireCount);
    points.clear();
    fireIndices.clear();
    heights.clear();
    if (count <= 0) return;
    points.reserve(count * 4);
    fireIndices.reserve(count * 4);
    heights.reserve(count * 4);
    const auto* dx = &fire->Property<int>(sdk::Inferno::__prop_GetFireDeltaX);
    const auto* dy = &fire->Property<int>(sdk::Inferno::__prop_GetFireDeltaY);
    const auto* dz = &fire->Property<int>(sdk::Inferno::__prop_GetFireDeltaZ);
    const auto* burning = &fire->Property<bool>(sdk::Inferno::__prop_IsFireBurning);
    for (int i = 0; i < count; ++i) {
        if (!burning[i]) continue;
        points.push_back(dt::Vector2{static_cast<float>(dx[i]), static_cast<float>(dy[i])});
        fireIndices.push_back(i);
        heights.push_back(static_cast<float>(dz[i]));
    }
    const auto& origin = fire->vtable->getAbsOrigin(fire);
    const auto centers = points.size();
    if (centers < 3) return;
    for (unsigned i = 0; i < centers; ++i) {
        for (int corner = 0; corner < 3; ++corner) {
            const float angle = corner * 2.0943952f;
            dt::Vector2 point{points[i].x + std::sin(angle) * 82.62742f, dy[i] + std::cos(angle) * 82.62742f};
            points.push_back(point);
            fireIndices.push_back(i);
            float sum = 0;
            int samples = 0;
            for (int j = 0; j < count; ++j) {
                if (burning[j] && dt::Vector2(dx[j] - point.x, dy[j] - point.y).norm2() < 6827.2905f) {
                    sum += dz[j];
                    ++samples;
                }
            }
            heights.push_back(samples ? sum / samples : static_cast<float>(dz[i]));
        }
    }
    const auto& triangles = mesh.triangulate(points);
    if (triangles.empty()) return;
    auto& list = context->GetRenderList();
    list.BindTexture(nullptr);
    void* data;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex3DFormat, data, triangles.size() * 3, sizeof(gfx::Vertex3D));
    auto* vertex = static_cast<gfx::Vertex3D*>(data);
    for (const auto& triangle : triangles) {
        for (const auto* point : {triangle.a, triangle.b, triangle.c}) {
            const Vector3 position{origin.x + point->x, origin.y + point->y, origin.z + heights[point - points.data()]};
            const Vector3 delta{position.x - origin.x, position.y - origin.y, position.z - origin.z};
            const float alpha = 10000 / (delta.LengthSqr() + std::numeric_limits<float>::epsilon());
            color.a = static_cast<unsigned char>(std::clamp(alpha, 0.0f, 0.8f) * 255);
            *vertex++ = {position.x, position.y, position.z, 0, 0, color};
        }
    }
}
void EspInferno::DrawWarning(gfx::RenderContext* context, sdk::Inferno* fire, const Vector3& origin) {
    float x, y, angle = 0;
    if (!g_espOverlay->WorldToScreen(origin, &x, &y) || x < 0 || y < 0 ||
        x > context->GetScreenWidth() || y > context->GetScreenHeight()) {
        const auto& eye = g_espOverlay->GetViewPosition();
        Vector3 delta{origin.x - eye.x, origin.y - eye.y, origin.z - eye.z};
        if (delta.LengthSqr() > 160000) return;
        g_espOverlay->CalcOutOfView(delta, &x, &y, &angle);
    }
    cheat::EspBuilderBase builder(g_espOverlay, context, GetRealTime());
    builder.SetBox(x - 10, y + 16, x + 10, y + 16, true);
    auto& settings = *g_menuVisualsEsp->GetEntityWeapon()->nades;
    const gfx::Color white{255,255,255,255};
    if (settings.timer->GetValue()) {
        const auto& globals = sdk::GlobalVars::Client();
        const float duration = sdk::inferno_flame_lifetime->SilentGetFloat();
        const float remaining = duration + spawnTimes[fire->networkable.vtable->entityIndex(&fire->networkable)]
                                - globals.tickcount * globals.interval_per_tick;
        const float fraction = std::clamp(remaining, 0.0f, duration) / duration;
        builder.DrawBar(std::clamp(fraction, 0.0f, 1.0f), -1, cheat::EspPosition::Top, white, white);
    }
    if (!settings.name->GetValue() && !settings.icon->GetValue()) return;
    auto* icon = g_weaponIconAtlas->GetIcon(g_renderResources, 46, true);
    if (icon && icon->texture.Get()) builder.DrawIcon(icon->texture.Get(), icon->width, icon->height, cheat::EspPosition::Top, white);
    x += std::sin(angle) * 24;
    y += std::cos(angle) * 24;
    gfx::CanvasRect pointer(&context->GetRenderList(), arrow.Get());
    pointer.SetRotation(std::numbers::pi_v<float> + angle);
    pointer.DrawFilled(x - 10, y - 10, x + 10, y + 10);
}
}
