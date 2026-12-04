#include "esp_entity_base.hpp"
#include "../csgo-ui-x86/menu_controls.hpp"

namespace aw::csgo::mod {
using aw::csgo::ui::detail::makeControl;
using aw::csgo::ui::detail::setChecked;
using aw::ui::Checkbox;
using aw::ui::Combobox;
using aw::ui::Multibox;
using cheat::EspPosition;

EspElementAmmo::EspElementAmmo(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Ammo", "ammo", "Amount of ammo left in weapon.");
    setChecked(*enabled, true);
    AddColor(enabled.get(), 1, {0, 83, 166, 255}, "clr2");
    AddColor(enabled.get(), 0, {0, 136, 236, 255}, "clr1");
    SetAnchor(enabled.get(), EspPosition::Bottom);
}
EspElementAmmo::~EspElementAmmo() = default;
bool EspElementAmmo::IsEnabled() { return enabled->GetValue(); }

EspElementArmor::EspElementArmor(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Armor", "armor", "Indicate helmet and kevlar.");
    setChecked(*enabled, true);
    colors.resize(2);
    AddColor(enabled.get(), 0, {255, 255, 255, 255}, "clr1");
    SetAnchor(enabled.get(), EspPosition::Left);
}
EspElementArmor::~EspElementArmor() = default;
bool EspElementArmor::IsEnabled() { return enabled->GetValue(); }

EspElementBarrel::EspElementBarrel(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Barrel", "barrel", "Draw lines where players is looking.");
    setChecked(*enabled, false);
    AddColor(enabled.get(), 0, {168, 50, 83, 255}, "clr1");
}
EspElementBarrel::~EspElementBarrel() = default;
bool EspElementBarrel::IsEnabled() { return enabled->GetValue(); }

EspElementBox::EspElementBox(EspEntityBase* owner) : EspElementBase(owner) {
    mode = makeControl<Combobox>(owner, "Box", "box", "Draw 2D box around entity.");
    mode->SetOptions({"Off", "Outlined", "Thin Line"});
    mode->SetDefaultValue(1);
    precision = makeControl<Checkbox>(owner, "Box Precision", "precision", "Match 2D box with model bounds.");
    setChecked(*precision, false);
    AddColor(mode.get(), 0, {0, 0, 0, 255}, "clr1");
}
EspElementBox::~EspElementBox() = default;
bool EspElementBox::IsEnabled() { return mode->GetValue() > 0; }

EspElementC4Timer::EspElementC4Timer(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "C4 Timer", "c4timer", "Display time till C4 explosion.");
    setChecked(*enabled, true);
}
EspElementC4Timer::~EspElementC4Timer() = default;
bool EspElementC4Timer::IsEnabled() { return enabled->GetValue(); }

EspElementDangerZone::EspElementDangerZone(EspEntityBase* owner) : EspElementBase(owner) {
    items = makeControl<Checkbox>(owner, "Danger Zone Items", "dzitems", "Various items from danger zone.");
    turret = makeControl<Checkbox>(owner, "Danger Zone Turret", "dzturret", "Turret from danger zone.");
}
EspElementDangerZone::~EspElementDangerZone() = default;
bool EspElementDangerZone::IsEnabled() { return items->GetValue() || turret->GetValue(); }

EspElementDefuser::EspElementDefuser(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Defuser", "defuser", "Display defusers when missing one.");
    setChecked(*enabled, true);
}
EspElementDefuser::~EspElementDefuser() = default;
bool EspElementDefuser::IsEnabled() { return enabled->GetValue(); }

EspElementDormant::EspElementDormant(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Dormant", "dormant", "Show dormant players.");
    setChecked(*enabled, true);
}
EspElementDormant::~EspElementDormant() = default;
bool EspElementDormant::IsEnabled() { return enabled->GetValue(); }

EspElementFlags::EspElementFlags(EspEntityBase* owner) : EspElementBase(owner) {
    group = makeControl<Multibox>(owner, "Flags", "flags", "Show player activity.");
    auto addOption = [&](Option& option, const char* label, const char* key, gfx::Color color) {
        option.check = makeControl<Checkbox>(group.get(), label, key);
        option.color = std::make_unique<aw::ui::ColorPicker>(option.check.get());
        option.color->SetValue(color);
        option.color->SetDefault();
    };
    addOption(defusing, "Defusing", "defusing", {244, 70, 66, 255});
    addOption(planting, "Planting", "planting", {244, 70, 66, 255});
    addOption(scoped, "Scoped", "scoped", {81, 191, 234, 255});
    addOption(reloading, "Reloading", "reloading", {237, 217, 78, 255});
    addOption(flashed, "Flashed", "flashed", {237, 217, 78, 255});
    addOption(hasDefuser, "Has Defuser", "hasdefuser", {255, 255, 255, 255});
    addOption(hasC4, "Has C4", "hasc4", {244, 70, 66, 255});
    addOption(fakeDucking, "Fake Ducking", "fakeduck", {60, 227, 60, 255});
    addOption(lagComp, "Lag Comp", "lagcomp", {60, 227, 60, 255});
    addOption(tickBase, "Tick Base", "tickbase", {60, 227, 60, 255});
    SetAnchor(group.get(), EspPosition::Right);
}
EspElementFlags::~EspElementFlags() = default;
bool EspElementFlags::IsEnabled() { return true; }

EspElementHealth::EspElementHealth(EspEntityBase* owner) : EspElementBase(owner) {
    group = makeControl<Multibox>(owner, "Health", "health", "Configure health options.");
    bar = makeControl<Checkbox>(group.get(), "Bar", "healthbar");
    setChecked(*bar, true);
    number = makeControl<Checkbox>(group.get(), "Number", "healthnum");
    setChecked(*number, false);
    emptyColor = makeControl<aw::ui::ColorPicker>(bar.get(), "", "healthclr2");
    emptyColor->SetValue({255, 0, 0, 255});
    emptyColor->SetDefault();
    fullColor = makeControl<aw::ui::ColorPicker>(bar.get(), "", "healthclr1");
    fullColor->SetValue({0, 255, 0, 255});
    fullColor->SetDefault();
    SetAnchor(group.get(), EspPosition::Left);
}
EspElementHealth::~EspElementHealth() = default;
bool EspElementHealth::IsEnabled() { return bar->GetValue() || number->GetValue(); }

EspElementMoney::EspElementMoney(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Money", "money", "Show amount of money player has.");
    setChecked(*enabled, false);
    AddColor(enabled.get(), 0, {116, 235, 52, 255}, "clr1");
    SetAnchor(enabled.get(), EspPosition::Right);
}
EspElementMoney::~EspElementMoney() = default;
bool EspElementMoney::IsEnabled() { return enabled->GetValue(); }

EspElementNades::EspElementNades(EspEntityBase* owner) : EspElementBase(owner) {
    group = makeControl<Multibox>(owner, "Nades", "nades", "Draw thrown nades.");
    name = makeControl<Checkbox>(group.get(), "Name", "name");
    setChecked(*name, false);
    icon = makeControl<Checkbox>(group.get(), "Icon", "icon");
    setChecked(*icon, true);
    timer = makeControl<Checkbox>(group.get(), "Detonate Timer", "timer");
    setChecked(*timer, true);
}
EspElementNades::~EspElementNades() = default;
bool EspElementNades::IsEnabled() { return name->GetValue() || icon->GetValue() || timer->GetValue(); }

EspElementNamePlayer::EspElementNamePlayer(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Name", "name", "Show player name.");
    setChecked(*enabled, true);
    AddColor(enabled.get(), 0, {255, 255, 255, 255}, "clr1");
    SetAnchor(enabled.get(), EspPosition::Top);
}
EspElementNamePlayer::~EspElementNamePlayer() = default;
bool EspElementNamePlayer::IsEnabled() { return enabled->GetValue(); }

EspElementNameWeapon::EspElementNameWeapon(EspEntityBase* owner) : EspElementBase(owner) {
    mode = makeControl<Combobox>(owner, "Name", "name", "Show weapon name.");
    mode->SetOptions({"Off", "Icon", "Name"});
    mode->SetDefaultValue(1);
    AddColor(mode.get(), 0, {255, 255, 255, 255}, "clr1");
    SetAnchor(mode.get(), EspPosition::Top);
}
EspElementNameWeapon::~EspElementNameWeapon() = default;
bool EspElementNameWeapon::IsEnabled() { return mode->GetValue() > 0; }

EspElementPing::EspElementPing(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Ping", "ping", "Show player ping.");
    AddColor(enabled.get(), 0, {255, 255, 255, 255}, "clr1");
    SetAnchor(enabled.get(), EspPosition::Right);
}
EspElementPing::~EspElementPing() = default;
bool EspElementPing::IsEnabled() { return enabled->GetValue(); }

EspElementSkeleton::EspElementSkeleton(EspEntityBase* owner) : EspElementBase(owner) {
    enabled = makeControl<Checkbox>(owner, "Skeleton", "skeleton", "Draw player skeleton.");
    setChecked(*enabled, false);
    AddColor(enabled.get(), 0, {105, 50, 168, 255}, "clr1");
}
EspElementSkeleton::~EspElementSkeleton() = default;
bool EspElementSkeleton::IsEnabled() { return enabled->GetValue(); }

EspElementWeapon::EspElementWeapon(EspEntityBase* owner) : EspElementBase(owner) {
    mode = makeControl<Combobox>(owner, "Weapon", "weapon", "Show weapons of player.");
    mode->SetOptions({"Off", "Icon", "Name"});
    mode->SetDefaultValue(1);
    filter = makeControl<Multibox>(owner, "Weapon Filter", "weaponfilter");
    active = makeControl<Checkbox>(filter.get(), "Active", "active");
    setChecked(*active, true);
    inventory = makeControl<Checkbox>(filter.get(), "Inventory", "inventory");
    setChecked(*inventory, false);
    nades = makeControl<Checkbox>(filter.get(), "Nades", "nades");
    setChecked(*nades, false);
    AddColor(mode.get(), 1, {231, 50, 46, 255}, "clr2");
    AddColor(mode.get(), 0, {255, 255, 255, 255}, "clr1");
    SetAnchor(mode.get(), EspPosition::Bottom);
}
EspElementWeapon::~EspElementWeapon() = default;
bool EspElementWeapon::IsEnabled() { return mode->GetValue() > 0; }
bool EspElementDangerZone::IsDzItems() { return items->GetValue(); }
bool EspElementDangerZone::IsDzTurret() { return turret->GetValue(); }
bool EspElementBox::IsPrecision() { return precision->GetValue(); }
void EspElementBox::SetColor(gfx::Color color) {
    colors[0]->SetValue(color);
    colors[0]->SetDefault();
}
}
