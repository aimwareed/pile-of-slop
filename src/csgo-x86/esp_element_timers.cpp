#include "esp_entity_base.hpp"
#include "../aw-core-x86/format.hpp"
#include "../aw-cheat-x86/esp_base.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace aw::csgo::mod {
void EspElementNades::Render(EspBuilder& builder) {
    auto* entity = builder.GetBaseEntity();
    if (!entity || !entity->IsA<sdk::BaseCSGrenadeProjectile>(true)) return;
    auto* grenade = reinterpret_cast<sdk::BaseCSGrenadeProjectile*>(entity);
    if (timer->GetValue() && entity->Property<int>(sdk::BaseCSGrenadeProjectile::__prop_GetExplodeEffectTickBegin) == 0 &&
        grenade->GetWeaponID() != sdk::CSWeaponID::Snowball) {
        auto& globals = sdk::GlobalVars::Client();
        float now = globals.tickcount * globals.interval_per_tick;
        float remaining = 0, duration = 0;
        if (entity->IsBaseClass(sdk::SmokeGrenadeProjectile::__table_DT_SmokeGrenadeProjectile, false)) {
            int tick = entity->Property<int>(sdk::SmokeGrenadeProjectile::__prop_GetSmokeEffectTickBegin);
            if (tick > 0) {
                duration = 18.05f;
                remaining = tick * globals.interval_per_tick + duration - now;
            }
        } else if (entity->IsBaseClass(sdk::DecoyProjectile::__table_DT_DecoyProjectile, false)) {
            int index = entity->networkable.vtable->entityIndex(&entity->networkable);
            if (auto found = decoyTimes.find(index); found != decoyTimes.end()) {
                duration = 14.0f;
                remaining = found->second + duration - now;
            }
        } else {
            auto id = grenade->GetWeaponID();
            duration = id == sdk::CSWeaponID::Molotov || id == sdk::CSWeaponID::Incendiary
                ? sdk::molotov_throw_detonate_time->SilentGetFloat() : 1.5f;
            remaining = entity->Property<float>(sdk::BaseCSGrenadeProjectile::__prop_GetSpawnTime) + duration - now;
        }
        if (duration > 0) {
            float fraction = std::clamp(remaining / duration, 0.0f, 1.0f);
            gfx::Color white{255, 255, 255, 255};
            builder.DrawBar(fraction, -1, cheat::EspPosition::Top, white, white);
        }
    }
    if (name->GetValue() || icon->GetValue())
        DrawWeapon(builder, static_cast<int>(grenade->GetWeaponID()), cheat::EspPosition::Top, icon->GetValue(),
                   {255, 255, 255, 255}, true);
}

void EspElementC4Timer::DrawC4Timer(EspBuilder& builder, sdk::PlantedC4* bomb, float x, float y) {
    auto* entity = reinterpret_cast<sdk::BaseEntity*>(bomb);
    float now = sdk::GlobalVars::Client().curtime;
    float blow = entity->Property<float>(sdk::PlantedC4::__prop_GetBlowTime) - now;
    float defuse = entity->Property<float>(sdk::PlantedC4::__prop_GetDefuseTime) - now;
    if (!entity->Property<sdk::BaseHandle>(sdk::PlantedC4::__prop_GetBombDefuser).Get())
        defuse = std::numeric_limits<float>::max();
    if (blow <= 0 || !entity->Property<bool>(sdk::PlantedC4::__prop_IsBombTicking)) return;

    constexpr float circle = 2.0f * std::numbers::pi_v<float>;
    auto angle = [](float seconds) {
        return std::clamp(seconds / sdk::mp_c4timer->SilentGetFloat() * circle, 0.0f, float(circle));
    };
    float blowAngle = angle(blow), defuseAngle = angle(defuse);
    auto* context = builder.GetContext();
    if (auto* esp = builder.GetEsp()) {
        float& nextTimer = blow < defuse ? blow : defuse;
        const auto label = FormatString("{:.1f}", nextTimer);
        gfx::CanvasText text(context ? &context->GetRenderList() : nullptr, esp->GetFontMain());
        text.SetText(label.c_str());
        text.SetColor({255, 255, 255, 255});
        text.DrawAlign(x, y, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
    }
    DrawTimerCircle(context, x, y, 17, 23, circle, {0, 0, 0, 150});
    DrawTimerCircle(context, x, y, 18, 22, blowAngle, {249, 96, 45, 255});
    if (defuse != std::numeric_limits<float>::max())
        DrawTimerCircle(context, x, y, 18, 22, defuseAngle, {0, 162, 232, 255});
}

void EspElementC4Timer::DrawTimerCircle(gfx::RenderContext* context, float x, float y, float innerRadius,
                                        float outerRadius, float angle, gfx::Color color) {
    constexpr float pi = std::numbers::pi_v<float>;
    int segments = static_cast<int>(outerRadius * pi);
    auto& list = context->GetRenderList();
    list.BindTexture(nullptr);
    void* data;
    list.DrawDynamicVertexPtr(gfx::PrimitiveType::Triangles, gfx::kVertex2DFormat, data, 6 * segments, sizeof(gfx::Vertex2D));
    auto* vertices = static_cast<gfx::Vertex2D*>(data);
    for (int i = 0; i < segments; ++i) {
        float start = 2.0f * pi * (static_cast<float>(i) / segments);
        float end = 2.0f * pi * (static_cast<float>(i + 1) / segments);
        auto vertex = [&](float arc, float radius) -> gfx::Vertex2D {
            float phase = -pi * 0.5f - arc;
            return {x + std::cos(phase) * radius, y + std::sin(phase) * radius, 0, 0, color};
        };
        auto a = vertex(start, innerRadius);
        auto b = vertex(std::min(end, angle), innerRadius);
        auto c = vertex(std::min(end, angle), outerRadius);
        auto d = vertex(start, outerRadius);
        *vertices++ = a;
        *vertices++ = b;
        *vertices++ = c;
        *vertices++ = c;
        *vertices++ = d;
        *vertices++ = a;
        if (end > angle) color = {0, 0, 0, 0};
    }
}
}
