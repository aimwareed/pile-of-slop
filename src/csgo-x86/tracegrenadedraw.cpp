#include "tracegrenadedraw.hpp"
#include "common_ui.hpp"
#include "esp_overlay.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/canvas_line.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include <algorithm>
#include <cmath>
#include <fmt/format.h>

namespace aw::csgo::mod {
EspGrenadeTrace::EspGrenadeTrace(gfx::RenderContext* renderContext) : context(renderContext) {}
EspGrenadeTrace::~EspGrenadeTrace() = default;

void EspGrenadeTrace::CalcStartParameters(Vector3& start, Vector3& velocity) {
    TraceGrenade::CalcStartParameters(start, velocity);
    phase = std::fmod(sdk::GlobalVars::Client().realtime * 6, 1.0f);
}

gfx::Color EspGrenadeTrace::GetColorFraction(float time) {
    if (detonationTime <= 0) return color;
    unsigned char hue, saturation, value;
    color.ToHSV(hue, saturation, value);
    float brightness = (std::clamp(time / detonationTime, 0.0f, 1.0f) + 1) * 0.5f;
    gfx::Color result;
    result.FromHSV(hue, saturation, static_cast<unsigned char>(brightness * value));
    return result;
}

void EspGrenadeTrace::OnTravel(const Vector3& start, const Vector3& end) {
    if (!drawPath) return;
    const float tick = sdk::GlobalVars::Client().interval_per_tick;
    const auto endColor = GetColorFraction(elapsed);
    gfx::CanvasLine line(context ? &context->GetRenderList() : nullptr);
    line.Draw3D(start, end, GetColorFraction(elapsed - tick), endColor);
    const Vector3 delta{end.x - start.x, end.y - start.y, end.z - start.z};
    Vector3 right, up;
    delta.Normalized().Vectors(right, up);
    auto drawMark = [&](const Vector3& point, gfx::Color tint) {
        line.Draw3D(point, {point.x + right.x * 4, point.y + right.y * 4, point.z + right.z * 4}, tint, tint);
    };
    if (elapsed == 0) drawMark(start, endColor);
    drawMark({start.x + delta.x * phase, start.y + delta.y * phase, start.z + delta.z * phase},
             GetColorFraction((elapsed - tick) + tick * phase));
}

void EspGrenadeTrace::OnBounce(const Vector3& end, const Vector3& normal) {
    if (!drawPath) return;
    auto tint = GetColorFraction(elapsed);
    tint.a = 127;
    gfx::CanvasCircle circle(context ? &context->GetRenderList() : nullptr);
    circle.SetColor(tint);
    circle.Draw3D(end, normal, 4, true, 4);
}

void EspGrenadeTrace::OnExplode(const Vector3& end) {
    using ID = sdk::CSWeaponID;
    auto* local = sdk::GetLocalPlayer();
    auto& config = *g_menuVisualsWorld;
    const auto& warning = player == local ? config.warnLocal :
                          local && local->IsEnemyTo(player) ? config.warnEnemy : config.warnFriendly;
    if (!warning->GetValue()) return;
    const bool fire = weaponID == ID::Molotov || weaponID == ID::Incendiary;
    if (!fire && weaponID != ID::HEGrenade) return;
    const float distance = CalcDistanceToTarget();
    const float damage = projectile ? projectile->Property<float>(sdk::BaseGrenade::__prop_GetDamage) : weaponData->damage;
    float radius = projectile ? projectile->Property<float>(sdk::BaseGrenade::__prop_GetDamageRadius) : weaponData->range;
    if (fire) radius = 192;
    const Vector3 up{0, 0, 1};
    auto* list = context ? &context->GetRenderList() : nullptr;
    gfx::CanvasCircle circle(list);
    if (distance >= radius) {
        auto tint = color;
        tint.a = 127;
        circle.SetColor(tint);
        circle.Draw3D(end, up, 16, true, 4);
        return;
    }
    if (fire) {
        circle.DrawFade3D(end, up, 192, {253,40,7,200}, {253,40,7,0}, 4);
    } else {
        const float falloff = std::exp((-1.5f / ((radius / 3) * radius)) * (distance * distance));
        circle.DrawFade3D(end, up, std::clamp(damage * falloff * 0.75f, 0.0f, 100.0f), {255,0,0,0}, {255,0,0,255}, 4);
    }
    float x, y;
    if (g_espOverlay->WorldToScreen(end, &x, &y)) {
        auto label = fmt::format("{:.1f}m", distance * 0.0254f);
        gfx::CanvasText text(list, g_espOverlay->GetFontMain());
        text.SetText(label.c_str());
        text.DrawAlign(static_cast<int>(x), static_cast<int>(y) - 10, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
    }
}
}
