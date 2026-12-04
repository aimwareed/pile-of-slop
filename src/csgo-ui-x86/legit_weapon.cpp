#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/radio.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;

LegitWeaponTab::LegitWeaponTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Weapon", "weapon");
    aiming = makeWeaponGroup(this, {328, 16, 296, automatic}, "Aiming", "aim");
    for (auto* entry : aiming->GetChildren()) {
        auto category = static_cast<WeaponEntry*>(entry)->category;
        bool dynamic = category == Sniper || category == Pistol || category == HeavyPistol;
        smooth.push_back(makeSlider(entry, "Smooth Factor", "smooth", "Smooth out aimbot movement.",
            0, 50, 0.1f, dynamic ? 2 : 4));
        auto& method = smoothType.emplace_back(makeControl<aw::ui::Radio>(entry, "Smooth Method", "smoothtype",
            "Method to use for smooth movement."));
        method->SetOptions({"Dynamic", "Static"});
        method->SetDefaultValue(dynamic ? 0 : 1);
        randomize.push_back(makeSlider(entry, "Randomize Factor", "randomize", "Randomize aimbot target position.", 0, 10, 0.1f, 4));
        curve.push_back(makeSlider(entry, "Curve Factor", "curve", "How non-linear the movement will be.", 0, 2, 0.05f, 0.5f));
    }

    visibility = makeWeaponGroup(this, {328, automatic, 296, automatic}, "Visibility", "vis");
    for (auto* entry : visibility->GetChildren()) {
        auto& wall = autoWall.emplace_back(makeControl<Checkbox>(entry, "Auto Wall", "autowall", "Fire through penetrable walls."));
        setChecked(*wall, false);
        auto& smoke = throughSmoke.emplace_back(makeControl<Checkbox>(entry, "Through Smoke", "smoke", "Fire through smoke."));
        setChecked(*smoke, false);
    }

    accuracy = makeWeaponGroup(this, {16, 16, 296, automatic}, "Accuracy", "accuracy");
    for (auto* entry : accuracy->GetChildren()) {
        auto category = static_cast<WeaponEntry*>(entry)->category;
        bool off = category == Pistol || category == HeavyPistol || category == Shotgun || category == Sniper || category == Scout;
        auto& mode = recoil.emplace_back(makeControl<aw::ui::Combobox>(entry, "Recoil Control System", "rcs",
            "Smoothly counter weapon recoil."));
        mode->SetOptions({"Off", "Aiming", "Aiming and Standalone"});
        mode->SetDefaultValue(off ? 0 : 2);
        horizontal.push_back(makeSlider(entry, "Horizontal Recoil", "hrecoil", "How much of horizontal recoil will be countered.",
            0, 100, 1, 50, aw::ui::SliderFormatPercent));
        vertical.push_back(makeSlider(entry, "Vertical Recoil", "vrecoil", "How much of vertical recoil will be countered.",
            0, 100, 1, 100, aw::ui::SliderFormatPercent));
    }

    target = makeWeaponGroup(this, {16, automatic, 296, automatic}, "Target", "target");
    for (auto* entry : target->GetChildren()) {
        auto category = static_cast<WeaponEntry*>(entry)->category;
        bool longerDelay = category == Sniper || category == Pistol || category == HeavyPistol;
        minimumFov.push_back(makeSlider(entry, "Minimum FOV Range", "minfov", "Minimum field of view for aim lock.", 0, 5, 0.1f, 0.5f));
        maximumFov.push_back(makeSlider(entry, "Maximum FOV Range", "maxfov", "Maximum field of view for aim lock.", 0, 30, 0.1f, 8));
        auto& sticky = nonSticky.emplace_back(makeControl<Checkbox>(entry, "Non-Sticky Target", "nst",
            "Drop target after it goes out of maximum FOV."));
        setChecked(*sticky, false);
        switchDelay.push_back(makeSlider(entry, "Target Switch Delay", "tsd", "Time aimbot will wait before switching target.",
            0, 1000, 10, 400, aw::ui::SliderFormatMilliseconds));
        firstShotDelay.push_back(makeSlider(entry, "First Shot Delay", "fsd", "Time till aimbot fires first shot.",
            0, 1000, 10, longerDelay ? 200 : 50, aw::ui::SliderFormatMilliseconds));
    }
}
LegitWeaponTab::~LegitWeaponTab() = default;
float LegitWeaponTab::GetMaxFOV() {
    return maximumFov[target->effectiveCategory]->GetValue();
}
void LegitWeaponTab::UpdateWeapon(WeaponType weapon) {
    aiming->UpdateWeapon(weapon);
    accuracy->UpdateWeapon(weapon);
    target->UpdateWeapon(weapon);
    visibility->UpdateWeapon(weapon);
}
}
