#include "rage_aimbot.hpp"
#include "common_ui.hpp"
#include "esp_overlay.hpp"
#include "serverstate.hpp"
#include "../aw-core-x86/round.hpp"
#include "../aw-gfx-x86/canvas_circle.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/radio.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/weapongroupbox.hpp"
#include <algorithm>
#include <cmath>

namespace aw::csgo::mod::impl {

bool RageAimbot::IsActive(LocalMoveBase* move) {
    if (!g_menuRagebot->IsMasterEnabled()) return false;
    return !move || move->player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
}

bool RageAimbot::IsAiming() { return aiming; }
bool RageAimbot::IsCustomFireMode() { return doubleFire || hideShots || defensiveFire; }
bool RageAimbot::IsAutoPeekReturning() { return returning; }
int RageAimbot::GetFireTickBase() { return fireTickBase; }
int RageAimbot::GetFireServerTick() { return fireServerTick; }
TraceHitChance* RageAimbot::GetHitChance() { return &hitChance; }

void RageAimbot::OnRender(gfx::RenderFrame& frame) {
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) peekState = 0;

    auto& settings = *g_menuRageAccuracy;
    if (settings.peekEnabled->GetValue() && settings.peekIndicator->GetValue() && peekState == 1) {
        const auto inner = (returning ? settings.peekColor1 : settings.peekColor2)->GetValue();
        auto outer = inner;
        outer.a >>= 1;
        gfx::CanvasCircle circle(&frame.context->GetRenderList());
        circle.DrawFade3D(peekOrigin, {0, 0, 1}, 10.0f, inner, outer, 1.0f);
    }
    DrawDoubleFireIndicator(frame);
}

void RageAimbot::DrawDoubleFireIndicator(gfx::RenderFrame& frame) {
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) return;
    const float x = RoundFloat(frame.context->GetScreenWidth() * 0.5f, 1.0f);
    const float y = RoundFloat(frame.context->GetScreenHeight() * 0.95f, 1.0f);
    if (!IsActive(nullptr)) return;

    const float fill = static_cast<float>(indicatorTicks) / g_serverState->GetMaxUserCmdProcessTicks();
    auto& settings = *g_menuRageAccuracy;
    const char* label;
    float marker;
    if (settings.fireMode[settings.attack->effectiveCategory]->GetValue() == 2 || defensiveFire) {
        label = "DEF";
        marker = 0.0f;
    } else if (doubleFire) {
        label = "DT";
        const int threshold = g_serverState->GetMaxUserCmdProcessTicks() - 4;
        marker = static_cast<float>(threshold) / g_serverState->GetMaxUserCmdProcessTicks();
    } else if (hideShots) {
        label = "HS";
        marker = 4.0f / g_serverState->GetMaxUserCmdProcessTicks();
    } else {
        return;
    }
    // In the x86 comparisons, an unordered fraction selects the upper bound.
    auto fraction = [](float value) { return value <= 1.0f ? std::max(0.0f, value) : 1.0f; };
    DrawStatusBar(frame, label, x, y, 128.0f, 13.0f, fraction(fill), fraction(marker));
}

void RageAimbot::DrawStatusBar(gfx::RenderFrame& frame, const char* label, float x, float y,
                              float width, float height, float fill, float marker) {
    auto& list = frame.context->GetRenderList();
    const float left = std::floor(x - width * 0.5f);
    const float top = std::floor(y - height * 0.5f);
    const float right = left + width, bottom = top + height;
    const float filledWidth = width * fill;
    const float filledLeft = x - filledWidth * 0.5f;
    const auto color = gfx::InterpolateColor({190, 30, 20, 255}, {36, 189, 86, 255}, fill).ToColor();

    gfx::CanvasRoundRect panel(&list);
    panel.SetRoundFactor(5.0f);
    panel.SetColor({0, 0, 0, 150});
    panel.Draw(left - 1, top - 1, right + 1, bottom + 1, true);
    panel.SetRoundFactor(4.0f);
    panel.SetColor(fill == 0 ? gfx::Color{100, 100, 100, 255} : gfx::Color{color.r, color.g, color.b, 64});
    if (fill > 0) {
        panel.Draw(left, top, right, bottom, true);
        panel.SetColor(color);
        panel.Draw(filledLeft, top, x + filledWidth * 0.5f, bottom, true);
    }

    if (marker != 0) {
        const float inset = width * marker * 0.5f;
        const float a = x - inset, b = x + inset;
        gfx::CanvasRect ticks(&list, nullptr);
        ticks.SetColor({0, 0, 0, 45});
        ticks.DrawFilled(a - 1, top, a, bottom);
        ticks.DrawFilled(b, top, b + 1, bottom);
        ticks.SetColor({250, 250, 250, 125});
        ticks.DrawFilled(a - 2, top, a - 1, bottom);
        ticks.DrawFilled(b + 1, top, b + 2, bottom);
    }

    auto drawLabel = [&](gfx::Color textColor) {
        gfx::CanvasText text(&list, g_espOverlay->GetFontSmall());
        text.SetText(label);
        text.SetColor(textColor);
        text.DrawAlign(x, y, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
    };
    if (fill > 0) {
        gfx::AutoScissorScope clip(frame.context, {static_cast<int>(filledLeft), static_cast<int>(top),
                                                  static_cast<int>(filledWidth), static_cast<int>(height)}, true);
        drawLabel({255, 255, 255, 200});
    } else {
        drawLabel({150, 150, 150, 200});
    }
}
}
