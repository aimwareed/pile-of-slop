#include "rage_antiaim.hpp"
#include "common_ui.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include "../csgo-ui-x86/antiaimselect.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"

namespace aw::csgo::mod::impl {
bool RageAntiAim::CheckCondition(sdk::CSPlayer* player, int buttons, bool useConditions) {
    if (!g_menuRagebot->IsMasterEnabled() || !sdk::IsLocalPlayerAlive()) return false;
    if (player->Property<unsigned char>(sdk::BaseEntity::__prop_GetMoveType) != 2) return false;
    const auto& settings = *g_menuRageAntiAim;
    if (useConditions && settings.use->GetValue() && (buttons & 0x20)) return false;
    if (auto* rules = sdk::CSGameRules::Get(); rules && useConditions && settings.freezeTime->GetValue()) {
        if (rules->IsFreezePeriod()) return false;
        const int phase = rules->GetGamePhase();
        if (phase == 4 || phase == 5) return false;
    }
    auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    if (!weapon || (useConditions && settings.knife->GetValue() && weapon->IsKnife())) return false;
    auto* data = weapon->GetCSWpnData();
    return !data || !useConditions || !settings.grenade->GetValue() || data->type != 9;
}

bool RageAntiAim::IsDesyncEnabled() {
    const auto& settings = *g_menuRageAntiAim;
    auto usesDesync = [](ui::AntiAimStyle style) {
        return style == ui::AntiAimStyle::Desync || style == ui::AntiAimStyle::DesyncJitter;
    };
    return usesDesync(settings.base->style) ||
           (settings.atEdges->GetValue() && (usesDesync(settings.left->style) || usesDesync(settings.right->style)));
}

void RageAntiAim::SwitchAntiAimSide(SwitchAntiAim side) {
    auto& selection = *g_menuRageAntiAim->base;
    const int choice = static_cast<int>(side);
    if (selection.style == ui::AntiAimStyle::Desync) {
        selection.angle = selection.defaultAngle = 180;
        auto& slider = *selection.rotation;
        const bool maximum = choice == 1 || (choice != 0 && slider.GetValue() <= 0);
        slider.SetValue(maximum ? slider.GetMax() : slider.GetMin());
    } else if (selection.style == ui::AntiAimStyle::DesyncJitter) {
        if (choice == 0 || choice == 1) {
            selection.angle = selection.defaultAngle = 90;
            jitterSide = choice == 1;
        } else {
            jitterSide = !jitterSide;
        }
    }
}
}
