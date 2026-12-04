#include "wallbanginfo.hpp"
#include "common_ui.hpp"
#include "esp_overlay.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>
#include "../aw-core-x86/format.hpp"

namespace aw {
template<> csgo::mod::EspWallbang* ModuleWithFactory<csgo::mod::EspWallbang>::CreateModule() {
    return new csgo::mod::impl::EspWallbang();
}
}
namespace aw::csgo::mod::impl {
EspWallbang::EspWallbang() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, 0, CallbackFlags::Default, &EspWallbang::OnRender);
}
void EspWallbang::OnRender(gfx::RenderFrame& frame) {
    const auto& config = *g_menuVisualsWorld;
    if (!g_menuVisuals->IsMasterEnabled() || !(config.wallDamage->GetValue() || config.wallCircle->GetValue() || config.wallCrosshair->GetValue())) return;
    if (g_menuVisualsOther->antiScreenshot->GetValue()) {
        auto* engine = sdk::EngineClient::Get();
        if (engine->vtable->isTakingScreenshot(engine)) return;
    }
    auto* local = sdk::GetLocalPlayer();
    if (!local) return;
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(local->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get());
    const auto eye = g_espOverlay->GetViewPosition();
    const auto forward = g_espOverlay->GetViewAngles().Forward();
    maxDistance = 0;
    if (weapon) {
        if (const auto* data = weapon->GetCSWpnData()) {
            maxDistance = std::max(0.0f, data->range - 8);
            baseDamage = static_cast<float>(data->damage);
        }
    }
    if (!trace.Init(local, weapon)) return;
    trace.Process(eye, {eye.x + forward.x * maxDistance, eye.y + forward.y * maxDistance, eye.z + forward.z * maxDistance}, 5);
    auto& list = frame.context->GetRenderList();
    auto& point = trace.surfacePoint;
    const Vector3 delta{point.x - eye.x, point.y - eye.y, point.z - eye.z};
    const float scale = std::clamp(delta.Length() * 0.001f, 0.0625f, 1.0f / 6);
    if (trace.exited && config.wallCircle->GetValue()) {
        const float ratio = baseDamage > 0 ? trace.damage / baseDamage : 0;
        auto inner = gfx::InterpolateColor({255,0,0,255}, {0,255,0,255}, ratio).ToColor();
        auto outer = inner;
        inner.a = 200;
        outer.a = 100;
        gfx::CanvasCircle circle(&list);
        circle.DrawFade3D(point, trace.normal, scale * 32, inner, outer, 8);
    }
    if (config.wallDamage->GetValue() && trace.exited && trace.travelAfterExit > 0) {
        const auto high = FormatString("{}", static_cast<int>(trace.damage * 4));
        const auto low = FormatString("{}", static_cast<int>(trace.damage * 1.25f));
        auto angles = trace.normal.Angles();
        const float yawDelta = forward.YawAngle() - trace.normal.YawAngle();
        if (trace.normal.z > 0.7f) angles.roll = yawDelta + 180;
        else if (trace.normal.z < -0.7f) angles.roll = 180 - yawDelta;
        Vector3 right, up;
        angles.Vectors(nullptr, &right, &up);
        gfx::CanvasText text(&list, g_espOverlay->GetFontBig());
        for (bool shadow : {true, false}) {
            text.SetColor(shadow ? gfx::Color{0,0,0,150} : gfx::Color{240,250,255,255});
            Vector3 center = point;
            if (shadow) {
                center.x -= (right.x + up.x) * 0.125f;
                center.y -= (right.y + up.y) * 0.125f;
                center.z -= (right.z + up.z) * 0.125f;
            }
            text.SetText(high.c_str());
            text.Draw3D({center.x + up.x * 4, center.y + up.y * 4, center.z + up.z * 4}, angles, scale);
            text.SetText(low.c_str());
            text.Draw3D({center.x - up.x * 4, center.y - up.y * 4, center.z - up.z * 4}, angles, scale);
        }
    }
    if (config.wallCrosshair->GetValue()) {
        const float x = frame.context->GetScreenWidth() * 0.5f, y = frame.context->GetScreenHeight() * 0.5f;
        gfx::CanvasRect rect(&list, nullptr);
        rect.SetColor(trace.exited ? gfx::Color{0,255,0,255} : gfx::Color{255,0,0,255});
        rect.DrawFilled(x - 3, y - 1, x + 3, y + 1);
        rect.DrawFilled(x - 1, y - 3, x + 1, y + 3);
    }
}
}
