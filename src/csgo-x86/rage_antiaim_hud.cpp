#include "rage_antiaim.hpp"
#include "common_modules.hpp"
#include "esp_overlay.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <algorithm>

namespace aw::csgo::mod::impl {
bool RageAntiAim::IsFakeDucking() { return fakeDucking; }

bool RageAntiAim::IsFakeDucking(sdk::CSPlayer* player, int) {
    const auto& key = g_menuRageAntiAim->fakeDuck;
    return g_input->IsButtonDown(key ? key->GetValue() : aw::hk::Button::None) && player->IsOnGround();
}

bool RageAntiAim::IsFakeExposeActive() { return exposeActive; }
void RageAntiAim::ApplyMicroMovementNextTick() { microMovementNextTick = true; }

void RageAntiAim::OnRender(gfx::RenderFrame& frame) { RenderFakeExposeBar(frame); }

void RageAntiAim::RenderFakeExposeBar(gfx::RenderFrame& frame) {
    if (!g_menuRagebot->IsMasterEnabled()) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player || !player->IsAlive()) return;

    const auto& control = g_menuRageAntiAim->exposeKey;
    const auto key = control ? control->GetValue() : aw::hk::Button::None;
    if (key == aw::hk::Button::None) exposeToggled = false;
    else if (g_input->IsButtonPressedFiltered(key)) exposeToggled = !exposeToggled;
    if (!exposeToggled) return;

    const float left = static_cast<float>(frame.context->GetScreenWidth() / 2 - 64);
    const float centerY = static_cast<float>(static_cast<int>(frame.context->GetScreenHeight() * 0.95f) - 32);
    const float fill = exposeFraction <= 1.0f ? std::max(0.1f, exposeFraction) : 1.0f;
    gfx::Color color = gfx::InterpolateColor({190, 30, 20, 255}, {36, 189, 86, 255}, fill).ToColor();
    if (player->Property<Vector3>(player->__offset_GetAbsVelocity()).LengthSqr() > 64.0f)
        color = {90, 90, 90, 200};

    auto& list = frame.context->GetRenderList();
    gfx::CanvasRoundRect bar(&list);
    bar.SetRoundFactor(5);
    bar.SetColor({0, 0, 0, 150});
    bar.Draw(left - 1, centerY - 9, left + 129, centerY + 9, true);
    bar.SetRoundFactor(4);
    bar.SetColor({50, 55, 60, 240});
    bar.Draw(left, centerY - 8, left + 128, centerY + 8, true);
    bar.SetColor(color);
    bar.Draw(left, centerY - 8, left + fill * 128, centerY + 8, true);

    gfx::CanvasText label(&list, g_espOverlay->GetFontMain());
    label.SetText("FAKE HEAD");
    label.SetColor({255, 255, 255, 200});
    label.DrawAlign(left + 64, centerY, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
}
}
