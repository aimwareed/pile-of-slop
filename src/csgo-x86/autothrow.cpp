#include "autothrow.hpp"
#include "common_ui.hpp"
#include "localmove.hpp"
#include "tracegrenade.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/interface.hpp"
#include "../csgo-sdk-x86/prediction.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include <limits>

namespace aw::csgo::mod::impl {
class AutoThrow : public mod::AutoThrow {
public:
    AutoThrow();
private:
    void OnPostMove(LocalPostMove&);
    aw::ui::Slider* GetDistanceSetting(sdk::CSPlayer* player) const;
    char field8 = 0;
    bool holdingAngles = false;
    float throwTime = 0;
    EulerAngles throwAngles;
};

AutoThrow::AutoThrow() {
    GetModuleSystem()->RegisterCallback(this, 0, CallbackFlags::Default, &AutoThrow::OnPostMove);
}

aw::ui::Slider* AutoThrow::GetDistanceSetting(sdk::CSPlayer* player) const {
    if (!g_menuMisc->IsMasterEnabled() || !g_menuMiscMovement->throwEnabled->GetValue() ||
        !sdk::IsLocalPlayerAlive()) return nullptr;
    auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    if (!entity) return nullptr;
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    const auto* data = weapon->GetCSWpnData();
    if (!data || data->type != 9) return nullptr;
    switch (static_cast<sdk::CSWeaponID>(weapon->GetItemDefinitionIndex())) {
    case sdk::CSWeaponID::HEGrenade:
        return g_menuMiscMovement->grenadeDistance.get();
    case sdk::CSWeaponID::Molotov:
    case sdk::CSWeaponID::Incendiary:
        return g_menuMiscMovement->incendiaryDistance.get();
    default:
        return nullptr;
    }
}

void AutoThrow::OnPostMove(LocalPostMove& move) {
    auto* setting = GetDistanceSetting(move.player);
    if (!setting) {
        holdingAngles = false;
        throwTime = 0;
        throwAngles.Clear();
        return;
    }
    const float maxDistance = setting->GetValue();
    const auto& globals = sdk::GlobalVars::Client();
    if (holdingAngles) {
        if (globals.curtime <= throwTime + 0.2f) move.command->viewAngles = throwAngles;
        else holdingAngles = false;
        return;
    }

    const EulerAngles inputAngles = move.inputAngles;
    float elapsed = 0;
    do {
        sdk::MovementData data{};
        auto* prediction = sdk::Prediction::Get();
        prediction->vtable->setupMove(prediction, move.player, move.command, sdk::GetMoveHelper(), &data);
        auto* movement = sdk::GameMovement::Get();
        movement->vtable->processMovement(movement, move.player, &data);
        prediction = sdk::Prediction::Get();
        prediction->vtable->finishMove(prediction, move.player, move.command, &data);
        elapsed += globals.interval_per_tick;
    } while (elapsed < 0.1f);

    TraceGrenade trace;
    if (!trace.Init(move.player)) return;
    trace.Process();
    float distance = trace.CalcDistanceToTarget();
    if (distance != std::numeric_limits<float>::max()) distance *= 0.0254f;
    if (distance < maxDistance) {
        move.command->buttons |= 1;
        holdingAngles = true;
        throwAngles = inputAngles;
        throwTime = globals.curtime;
    }
}
}

namespace aw {
template<> csgo::mod::AutoThrow* ModuleWithFactory<csgo::mod::AutoThrow>::CreateModule() {
    return new csgo::mod::impl::AutoThrow();
}
}
