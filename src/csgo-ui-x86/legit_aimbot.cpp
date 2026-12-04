#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "hitboxselect.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-hk-x86/inputbase.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Keybox;

LegitAimbotTab::LegitAimbotTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Aimbot", "aim");
    toggle = makeGroup(this, {16, 16, 296, automatic}, "Toggle");
    enabled = makeControl<Checkbox>(toggle.get(), "Enable", "enable", "Enables legit aimbot.");
    setChecked(*enabled, true);
    aimKey = makeControl<Keybox>(toggle.get(), "Aim Key", "key", "Set the aimbot on key.");
    aimKey->SetValue(aw::hk::Button::Mouse1);
    aimKey->SetDefault();
    toggleKey = makeControl<Keybox>(toggle.get(), "Toggle Key", "togglekey", "Set the toggle key to enable/disable aimbot.");

    weaponSettings = makeGroup(this, {16, automatic, 296, automatic}, "Weapon");
    autoFire = makeControl<Checkbox>(weaponSettings.get(), "Auto Fire", "autofire", "Fires without pressing any key.");
    setChecked(*autoFire, false);
    fireOnPress = makeControl<Checkbox>(weaponSettings.get(), "Fire On Press", "fireonpress", "Fires when pressing the aimbot key.");
    setChecked(*fireOnPress, true);
    pistolInterval = makeSlider(weaponSettings.get(), "Auto Pistol Interval", "autopistol",
        "Interval between shots for automatic mode.", 0, 500, 5, 150, aw::ui::SliderFormatMilliseconds);

    hitboxGroup = makeWeaponGroup(this, {328, 16, 296, automatic}, "Hitbox Selection", "hitbox");
    for (auto* entry : hitboxGroup->GetChildren()) {
        auto& boxes = *hitboxes.emplace_back(makeControl<HitboxSelection>(entry, "", "hitbox",
            "Order of hitboxes the aimbot will choose."));
        boxes.legend = {"Ignore", "Fourth", "Third", "Second", "First"};
        boxes.character = 0;
        using F = HitboxFactor;
        if (static_cast<WeaponEntry*>(entry)->category == Sniper)
            boxes.SetDefaultValue({F{0}, F{1}, F{0}, F{2}, F{1}});
        else
            boxes.SetDefaultValue({F{3}, F{2}, F{0}, F{1}});
        advance.push_back(makeSlider(entry, "Hitbox Advance Multiplier", "hitboxstep",
            "How fast aimbot should switch to the next hitbox.", 0, 4, 0.125f, 1.5f));
        auto& checkbox = nearest.emplace_back(makeControl<Checkbox>(entry, "Nearest To Crosshair", "nearest",
            "Priority hitbox nearest to crosshair as first."));
        setChecked(*checkbox, true);
    }
}
LegitAimbotTab::~LegitAimbotTab() = default;
void LegitAimbotTab::UpdateWeapon(WeaponType weapon) { hitboxGroup->UpdateWeapon(weapon); }
int LegitAimbotTab::GetHitboxOrderPriority(sdk::StudioHitbox* box, int index) {
    auto part = HitboxSelection::FromStudio(index, box);
    return static_cast<int>(hitboxes[hitboxGroup->effectiveCategory]->GetHitboxFactor(part));
}
}
