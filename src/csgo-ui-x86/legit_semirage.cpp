#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/radio.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Keybox;
using aw::ui::Radio;

LegitSemirageTab::LegitSemirageTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Semirage");
    aimbot = makeGroup(this, {16, 16, 296, automatic}, "Aimbot", "semirage");
    silentAimbot = makeControl<Checkbox>(aimbot.get(), "Silent Aimbot", "silentaimbot", "Autoaim when in Low FOV range.");
    setChecked(*silentAimbot, false);
    autoStop = makeControl<Checkbox>(aimbot.get(), "Auto Stop", "autostop", "Stop when aimbot fires to lower inaccuracy.");
    setChecked(*autoStop, false);
    position = makeGroup(this, {16, automatic, 296, automatic}, "Position Adjustment", "posadj");
    backtracking = makeControl<Checkbox>(position.get(), "Backtracking", "backtrack", "Aim at enemy history positions.");
    setChecked(*backtracking, false);
    resolver = makeControl<Checkbox>(position.get(), "Resolver", "resolver", "Improve accuracy when shooting at enemy anti-aim.");
    setChecked(*resolver, false);

    antiAim = makeGroup(this, {328, 16, 296, automatic}, "Anti-Aim", "antiaim");
    type = makeControl<Radio>(antiAim.get(), "Type", "type", "Maximum affects visible animation.");
    type->SetOptions({"Off", "Minimum", "Maximum"});
    offKey = makeControl<Keybox>(antiAim.get(), "Off Side", "offkey", "Turn off desync.");
    leftKey = makeControl<Keybox>(antiAim.get(), "Left Side", "leftkey", "Desync to left side.");
    rightKey = makeControl<Keybox>(antiAim.get(), "Right Side", "rightkey", "Desync to right side.");
    autoKey = makeControl<Keybox>(antiAim.get(), "Auto Side", "autokey", "Desync with auto selected side.");
    enemy = makeControl<Checkbox>(antiAim.get(), "On Enemy Aiming", "enemy", "Activate anti-aim only when enemy is aiming at you.");
    onKnife = makeControl<Checkbox>(antiAim.get(), "Disable On Knife", "onknife", "Disable anti-aim when holding knife.");
    setChecked(*onKnife, true);
    onGrenade = makeControl<Checkbox>(antiAim.get(), "Disable On Grenade", "ongrenade", "Disable anti-aim when holding a grenade.");
    setChecked(*onGrenade, true);
}
LegitSemirageTab::~LegitSemirageTab() = default;
}
