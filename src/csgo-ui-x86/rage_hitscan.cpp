#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "wnd_playerlist.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-x86/common_ui.hpp"
#include "../aw-core-x86/format.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Multibox;

void SliderFormatMinDamage(aw::ui::Slider* slider, char* buffer) {
    FormatStringBufferN(buffer, 128, "{} HP", static_cast<int>(slider->GetValue() + 0.5f));
}

void SliderFormatMinDamageTolerance(aw::ui::Slider* slider, char* buffer) {
    if (slider->GetValue() <= 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }
    FormatStringBufferN(buffer, 128, "{}+ HP", static_cast<int>(slider->GetValue() + 0.5f));
}

RageHitscanTab::RageHitscanTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Hitscan", "hitscan");
    hitbox = makeWeaponGroup(this, {16, 16, 296, 240}, "Hitbox", "hitbox", Shared);
    for (auto* entry : hitbox->GetChildren()) {
        auto* h = head.emplace_back(makeControl<Multibox>(entry, "Head", "head", "Configure head prioritization.")).get();
        setChecked(*headPriority.emplace_back(makeControl<Checkbox>(h, "Priority", "priority", "Always prioritize headaim.")), true);
        headExposed.push_back(makeControl<Checkbox>(h, "Exposed", "exposed", "Headaim when optimal."));
        auto* b = body.emplace_back(makeControl<Multibox>(entry, "Body", "body", "Configure body prioritization.")).get();
        bodyPriority.push_back(makeControl<Checkbox>(b, "Priority", "priority", "Always prioritize bodyaim."));
        setChecked(*bodyLethal.emplace_back(makeControl<Checkbox>(b, "Lethal", "lethal", "Bodyaim when shot will be lethal.")), true);
        bodyExposed.push_back(makeControl<Checkbox>(b, "Exposed", "exposed", "Bodyaim when head is covered by wall."));
        auto* l = limbs.emplace_back(makeControl<Multibox>(entry, "Limbs", "limbs", "Configure limbs prioritization.")).get();
        limbsExposed.push_back(makeControl<Checkbox>(l, "Exposed", "exposed", "Target limbs when other body parts are behind wall."));
    }

    extra = makeWeaponGroup(this, {16, automatic, 296, automatic}, "Extra", "extra", Shared);
    for (auto* entry : extra->GetChildren()) {
        auto* options = safePoint.emplace_back(makeControl<Multibox>(entry, "Safe Point", "safepoint",
            "Prefer hitbox overlaps or force waiting for overlap.")).get();
        setChecked(*preferHead.emplace_back(makeControl<Checkbox>(options, "Head", "head")), true);
        preferBody.push_back(makeControl<Checkbox>(options, "Body", "body"));
        preferLimbs.push_back(makeControl<Checkbox>(options, "Limbs", "limbs"));
        forceHead.push_back(makeControl<Checkbox>(options, "Force Head", "forcehead"));
        forceBody.push_back(makeControl<Checkbox>(options, "Force Body", "forcebody"));
        forceLimbs.push_back(makeControl<Checkbox>(options, "Force Limbs", "forcelimbs"));
        auto& prediction = safePrediction.emplace_back(makeControl<Checkbox>(entry, "Safe Prediction", "safepred",
            "Account for prediction errors."));
        setChecked(*prediction, false);
    }

    accuracy = makeWeaponGroup(this, {328, 16, 296, 240}, "Accuracy", "accuracy", Shared);
    for (auto* entry : accuracy->GetChildren()) {
        setChecked(*autoWall.emplace_back(makeControl<Checkbox>(entry, "Auto Wall", "autowall", "Shoot through penetrable walls.")), true);
        minDamage.push_back(makeSlider(entry, "Min Damage", "mindamage", "Minimum damage required for aimbot to shoot.",
            1, 100, 1, 1, SliderFormatMinDamage));
        minDamageTolerance.push_back(makeSlider(entry, "Min Damage Tolerance", "mindamagehp", "Adjust player health for inaccuracies.",
            0, 30, 1, 0, SliderFormatMinDamageTolerance));
        hitChance.push_back(makeSlider(entry, "Hit Chance", "hitchance", "Counter missing due to weapon inaccuracy.",
            0, 100, 1, 50, aw::ui::SliderFormatPercent));
        burstChance.push_back(makeSlider(entry, "Hit Chance Burst", "hitchanceburst", "Hit chance for next shots in warp fire mode.",
            0, 100, 1, 50, aw::ui::SliderFormatPercent));
    }
}
RageHitscanTab::~RageHitscanTab() = default;

void RageHitscanTab::Update(aw::ui::ObjectUpdate& update) {
    using aw::ui::ObjectFlag;
    auto category = hitbox->selected;
    headExposed[category]->SetFlag(ObjectFlag::Disabled, headPriority[category]->GetValue(), false);
    bodyLethal[category]->SetFlag(ObjectFlag::Disabled, bodyPriority[category]->GetValue(), false);
    bodyExposed[category]->SetFlag(ObjectFlag::Disabled, bodyPriority[category]->GetValue(), false);
    category = extra->selected;
    forceHead[category]->SetFlag(ObjectFlag::Disabled, !preferHead[category]->GetValue(), false);
    forceBody[category]->SetFlag(ObjectFlag::Disabled, !preferBody[category]->GetValue(), false);
    forceLimbs[category]->SetFlag(ObjectFlag::Disabled, !preferLimbs[category]->GetValue(), false);
    Tab::Update(update);
}

void RageHitscanTab::UpdateWeapon(WeaponType weapon) {
    hitbox->UpdateWeapon(weapon);
    accuracy->UpdateWeapon(weapon);
    extra->UpdateWeapon(weapon);
}

bool RageHitscanTab::IsBodyAimExposed(sdk::CSPlayer* player) {
    int value = mod::g_menuPlayerList->GetBodyAimOverride(player);
    return value > 0 ? value == 1 : bodyExposed[hitbox->effectiveCategory]->GetValue();
}

bool RageHitscanTab::IsBodyAimPriority(sdk::CSPlayer* player) {
    int value = mod::g_menuPlayerList->GetBodyAimOverride(player);
    return value > 0 ? value == 3 : bodyPriority[hitbox->effectiveCategory]->GetValue();
}

bool RageHitscanTab::IsForceHeadOverlap(sdk::CSPlayer* player) {
    int value = mod::g_menuPlayerList->GetSafePointHeadOverride(player);
    return value > 0 ? value == 3 : forceHead[extra->effectiveCategory]->GetValue();
}

bool RageHitscanTab::IsPreferHeadOverlap(sdk::CSPlayer* player) {
    int value = mod::g_menuPlayerList->GetSafePointHeadOverride(player);
    return value > 0 ? value == 1 : preferHead[extra->effectiveCategory]->GetValue();
}
} // namespace aw::csgo::ui
