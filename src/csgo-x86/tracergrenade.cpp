#include "tracergrenade.hpp"
#include "common_ui.hpp"
#include "esp_overlay.hpp"
#include "tracegrenadedraw.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"

namespace aw {
template<> csgo::mod::EspGrenadeOverlay* ModuleWithFactory<csgo::mod::EspGrenadeOverlay>::CreateModule() {
    return new csgo::mod::impl::EspGrenadeOverlay();
}
}
namespace aw::csgo::mod::impl {
EspGrenadeOverlay::EspGrenadeOverlay() {
    static_cast<ModuleSystem*>(mgr)->RegisterCallback(this, -1000, CallbackFlags::Default, &EspGrenadeOverlay::OnEspDraw);
}

void EspGrenadeOverlay::OnEspDraw(EspDraw& event) {
    const auto& config = *g_menuVisualsWorld;
    struct Settings {
        bool trace, warn;
        gfx::Color color;
        bool enabled() const { return trace || warn; }
    };
    const Settings local{config.tracerLocal->GetValue(), config.warnLocal->GetValue(), config.tracerLocalColor->GetValue()};
    const Settings friendly{config.tracerFriendly->GetValue(), config.warnFriendly->GetValue(), config.tracerFriendlyColor->GetValue()};
    const Settings enemy{config.tracerEnemy->GetValue(), config.warnEnemy->GetValue(), config.tracerEnemyColor->GetValue()};
    if (!local.enabled() && !friendly.enabled() && !enemy.enabled()) return;
    auto simulate = [&](auto* entity, const Settings& settings) {
        if (!settings.enabled()) return;
        EspGrenadeTrace tracer(event.context);
        tracer.SetTracer(settings.trace, settings.color);
        if (tracer.Init(entity)) tracer.Process();
    };
    for (auto* player : *event.players) {
        if (player == event.local || player->networkable.vtable->isDormant(&player->networkable)) continue;
        simulate(player, player->IsEnemyTo(event.local) ? enemy : friendly);
    }
    if (local.enabled()) {
        auto* weapon = event.local->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
        if (!weapon || !weapon->IsBaseClass(sdk::BaseCSGrenade::__table_DT_BaseCSGrenade, true) ||
            !weapon->Property<bool>(sdk::BaseCSGrenade::__prop_IsRedraw)) simulate(event.local, local);
    }
    for (auto* projectile : *event.projectiles) {
        auto* thrower = projectile->Property<sdk::BaseHandle>(sdk::BaseGrenade::__prop_GetThrower).Get();
        simulate(projectile, thrower == event.local ? local : event.local->IsEnemyTo(projectile) ? enemy : friendly);
    }
}
}
