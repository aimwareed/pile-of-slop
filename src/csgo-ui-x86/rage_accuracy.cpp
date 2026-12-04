#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/radio.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Multibox;

RageAccuracyTab::RageAccuracyTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Accuracy", "accuracy");
    attack = makeWeaponGroup(this, {16, 16, 296, automatic}, "Attack", "attack", Shared);
    attack->includeKnife = true;
    for (auto* entry : attack->GetChildren()) {
        auto& mode = fireMode.emplace_back(makeControl<aw::ui::Radio>(entry, "Fire Mode", "fire", "Enable firing modifications."));
        mode->SetOptions({"Off", "Shift Fire", "Defensive Fire", "Defensive Warp Fire"});
        mode->SetDescriptions({"Regular firing mode.", "Hide your on shot head hitbox.",
            "Use wall edges to cover yourself.", "Warp move while firing two bullets."});
        mode->SetDefaultValue(0);
    }

    movement = makeGroup(this, {16, automatic, 296, automatic}, "Movement", "movement");
    slowKey = makeControl<aw::ui::Keybox>(movement.get(), "Slow Walk Key", "slowkey", "Slow down player movement while holding this key.");
    slowSpeed = makeSlider(movement.get(), "Slow Walk Speed", "slowspeed", "Scale movement speed by this value.",
        1, 100, 1, 30, aw::ui::SliderFormatPercent);
    quickStop = makeControl<Checkbox>(movement.get(), "Quick Stop", "quickstop", "Makes you stop faster by counter strafing.");
    setChecked(*quickStop, true);

    automate = makeWeaponGroup(this, {328, 16, 296, automatic}, "Automate", "auto", Shared);
    for (auto* entry : automate->GetChildren()) {
        const auto category = static_cast<WeaponEntry*>(entry)->category;
        // Each vector keeps a slot for every category, even where the control is absent.
        auto& fire = autoFire.emplace_back();
        auto& autoPistol = pistol.emplace_back();
        auto& autoRevolver = revolver.emplace_back();
        if (category == Shared || category == Pistol || category == HeavyPistol || category == Scout || category == Sniper) {
            fire = makeControl<Multibox>(entry, "Auto Fire", "fire");
            autoPistol = makeControl<Checkbox>(fire.get(), "Auto Pistol", "pistol", "Makes all weapons fire in full auto mode.");
            setChecked(*autoPistol, true);
            if (category == Shared || category == HeavyPistol) {
                autoRevolver = makeControl<Checkbox>(fire.get(), "Auto Revolver", "revolver", "Auto cocks the revolver for quicker fire.");
                setChecked(*autoRevolver, true);
            }
        }
        auto& scopeOptions = autoScope.emplace_back();
        auto& scopeOn = scope.emplace_back();
        auto& scopeOff = unscope.emplace_back();
        if (category == Shared || category == Scout || category == AutoSniper || category == Sniper) {
            scopeOptions = makeControl<Multibox>(entry, "Auto Scope", "scopeopts");
            scopeOn = makeControl<Checkbox>(scopeOptions.get(), "Scope", "scope", "Scope automatically when firing.");
            setChecked(*scopeOn, true);
            scopeOff = makeControl<Checkbox>(scopeOptions.get(), "Unscope", "unscope", "Unscope when not attacking.");
            setChecked(*scopeOff, false);
        }

        auto* options = autoStop.emplace_back(makeControl<Multibox>(entry, "Auto Stop", "stopopts")).get();
        auto add = [options](auto& slots, const char* name, const char* key, const char* description, bool checked = false) {
            auto& control = slots.emplace_back(makeControl<Checkbox>(options, name, key, description));
            setChecked(*control, checked);
        };
        add(stop, "Stop", "stop", "Counter strafe when shooting to lower inaccuracy.", true);
        add(slowWalk, "Slow Walk", "slowwalk", "Allow slow walk movement during auto stop.", category != Scout && category != Sniper);
        add(duck, "Duck", "duck", "Duck during auto stop to further increase accuracy.");
        add(early, "Early", "early", "Stop earlier for higher initial accuracy.", true);
        add(warp, "Warp", "warp", "Gain weapon accuracy quicker with warp fire.");
        add(inMolotov, "In Molotov", "inmolotov", "Allow auto stop within a molotov radius.");
        add(inAir, "In Air", "inair", "Allow auto stop while airbourne.");
        add(betweenShots, "Between Shots", "betweenshots", "Enable continuous auto stop between shots.");
    }

    walkbot = makeGroup(this, {328, automatic, 296, automatic}, "Walkbot", "walkbot");
    peekEnabled = makeControl<Checkbox>(walkbot.get(), "Auto Peek Enable", "peek");
    peekKey = makeControl<aw::ui::Keybox>(walkbot.get(), "Auto Peek Key", "peekkey");
    peekIndicator = makeControl<Checkbox>(walkbot.get(), "Auto Peek Indicator", "peekind");
    peekColor1 = makeControl<aw::ui::ColorPicker>(peekIndicator.get(), "", "clr1");
    peekColor1->SetValue({0, 255, 0, 255});
    peekColor1->SetDefault();
    peekColor2 = makeControl<aw::ui::ColorPicker>(peekIndicator.get(), "", "clr2");
    peekColor2->SetValue({255, 0, 0, 255});
    peekColor2->SetDefault();
    peekType = makeControl<aw::ui::Combobox>(walkbot.get(), "Auto Peek Type", "peektype");
    peekType->SetOptions({"Hold", "Toggle"});
    peekType->SetDefaultValue(0);
    peekOrigin = makeControl<Checkbox>(walkbot.get(), "Auto Peek Maintain Origin", "peekorigin",
        "Keep origin between shots when holding auto peek.");
}

RageAccuracyTab::~RageAccuracyTab() = default;

void RageAccuracyTab::Update(aw::ui::ObjectUpdate& update) {
    using aw::ui::ObjectFlag;
    slowSpeed->SetFlag(ObjectFlag::Hidden, slowKey->GetValue() == aw::hk::Button::None, false);
    const bool hidePeek = !peekEnabled->GetValue();
    peekKey->SetFlag(ObjectFlag::Hidden, hidePeek, false);
    peekIndicator->SetFlag(ObjectFlag::Hidden, hidePeek, false);
    peekType->SetFlag(ObjectFlag::Hidden, hidePeek, false);
    peekOrigin->SetFlag(ObjectFlag::Hidden, hidePeek || peekType->GetValue() != 0, false);
    Tab::Update(update);
}

bool RageAccuracyTab::IsAutoScope() {
    const auto& checkbox = scope[automate->effectiveCategory];
    return checkbox && checkbox->GetValue();
}
void RageAccuracyTab::UpdateWeapon(WeaponType weapon) {
    attack->UpdateWeapon(weapon);
    automate->UpdateWeapon(weapon);
}
} // namespace aw::csgo::ui
