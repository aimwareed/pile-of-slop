#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "hitboxselect.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../csgo-sdk-x86/bonesetup.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Slider;

LegitTriggerbotTab::LegitTriggerbotTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Triggerbot", "trg");
    toggle = makeGroup(this, {16, 16, 296, automatic}, "Toggle");
    enabled = makeControl<Checkbox>(toggle.get(), "Enable", "enable", "Enables triggerbot.");
    setChecked(*enabled, true);
    triggerKey = makeControl<aw::ui::Keybox>(toggle.get(), "Trigger Key", "key", "Activate triggerbot on key press.");
    autoFire = makeControl<Checkbox>(toggle.get(), "Auto Fire", "autofire", "Let triggerbot fire without pressing any key.");

    weaponSettings = makeWeaponGroup(this, {16, automatic, 296, automatic}, "Weapon", "weapon");
    for (auto* entry : weaponSettings->GetChildren()) {
        delay.push_back(makeSlider(entry, "Trigger Delay", "delay", "Delay shot after trigger lock.",
            0, 500, 5, 0, aw::ui::SliderFormatMilliseconds));
        burst.push_back(makeSlider(entry, "Trigger Burst", "burst", "Keep firing after trigger lock.",
            0, 500, 5, 200, aw::ui::SliderFormatMilliseconds));
        auto& chance = hitChance.emplace_back(makeControl<Slider>(entry, "Hit Chance", "hitchance",
            "Minimum chance to hit before triggerbot shoots."));
        chance->SetDefaultValue(50);
        chance->SetRange(0, 100, 1);
        chance->SetFormat(aw::ui::SliderFormatPercent);
        auto& checkbox = antiRecoil.emplace_back(makeControl<Checkbox>(entry, "Anti-Recoil", "antirecoil",
            "Account for recoil when trigger scanning."));
        setChecked(*checkbox, true);
    }
    hitboxGroup = makeWeaponGroup(this, {328, 16, 296, automatic}, "Hitbox Scan", "hitbox");
    for (auto* entry : hitboxGroup->GetChildren()) {
        auto& boxes = *hitboxes.emplace_back(makeControl<HitboxSelection>(entry, "", "hitbox", "Trigger on selected hitboxes."));
        boxes.legend = {"Ignore", "Trigger"};
        boxes.mode = HitboxSelection::Toggle;
        boxes.character = 1;
        using F = HitboxFactor;
        boxes.SetDefaultValue({F{1}, F{1}, F{0}, F{1}});
    }
}
LegitTriggerbotTab::~LegitTriggerbotTab() = default;
void LegitTriggerbotTab::UpdateWeapon(WeaponType weapon) {
    hitboxGroup->UpdateWeapon(weapon);
    weaponSettings->UpdateWeapon(weapon);
}
void LegitTriggerbotTab::GetScanHitboxes(sdk::StudioHitboxSet* set, int* indices, int* count) {
    auto* boxes = reinterpret_cast<sdk::StudioHitbox*>(reinterpret_cast<char*>(set) + set->hitboxOffset);
    int used = 0;
    for (int i = 0; i < set->count; ++i) {
        auto part = HitboxSelection::FromStudio(i, boxes + i);
        if (hitboxes[hitboxGroup->effectiveCategory]->GetHitboxFactor(part) == HitboxFactor::Off) continue;
        indices[used++] = i;
        if (used >= *count) break;
    }
    *count = used;
}
}
