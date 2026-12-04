#include "menu_pages.hpp"
#include "weapon_menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/radio.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;

RageAimbotTab::RageAimbotTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Aimbot", "aim");
    toggle = makeGroup(this, {16, 16, 296, 248}, "Toggle");
    enabled = makeControl<aw::ui::Radio>(toggle.get(), "Aimbot", "enable", "Enables rage aimbot.");
    enabled->SetOptions({"Off", "Automatic", "Aim On Press"});
    enabled->SetDefaultValue(1);
    knife = makeControl<aw::ui::Radio>(toggle.get(), "Knifebot", "knife",
        "Automatically knife when your target is in range.");
    knife->SetOptions({"Off", "Default", "Only Backstab", "Quick Stab"});
    knife->SetDefaultValue(0);

    aiming = makeGroup(this, {16, automatic, 296, 300}, "Aiming Adjustment", "aimadj");
    silentAim = makeControl<Checkbox>(aiming.get(), "Silent Aim", "silentaim", "Suppress view movement when aimbotting.");
    setChecked(*silentAim, false);
    antiRecoil = makeControl<Checkbox>(aiming.get(), "Anti-Recoil", "antirecoil", "Counter weapon recoil for higher accuracy.");
    setChecked(*antiRecoil, true);

    position = makeGroup(this, {328, 16, 296, automatic}, "Position Adjustment", "posadj");
    resolver = makeControl<aw::ui::Combobox>(position.get(), "Resolver", "resolver", "Improve accuracy against enemy anti-aim.");
    resolver->SetOptions({"Off", "Resolve", "Resolve (Roll Disabled)"});
    resolver->SetDefaultValue(1);
    backtracking = std::make_unique<aw::ui::Multibox>(position.get());
    backtracking->SetName("Backtracking");
    backtrack = makeControl<Checkbox>(backtracking.get(), "Backtrack", "backtrack", "Aim at enemy past positions.");
    setChecked(*backtrack, false);
    priority = makeControl<Checkbox>(backtracking.get(), "Priority", "prioritybacktrack",
        "Prioritize on shot or exposed enemy hitboxes.");
    setChecked(*priority, true);
    futureAim = makeControl<Checkbox>(position.get(), "Future Aim", "futureaim", "Counter lag compensation exploits.");
    setChecked(*futureAim, false);

    target = makeGroup(this, {328, automatic, 296, 300}, "Target", "target");
    selection = makeControl<aw::ui::Combobox>(target.get(), "Selection Mode", "selection", "Choose target selection priority.");
    selection->SetOptions({"Lowest Health", "Closest Distance", "Switch Per Shot", "Scoreboard KDR"});
    selection->SetDefaultValue(0);
    fov = makeSlider(target.get(), "FOV", "fov", "Maximum field of view the aimbot will target within.",
        1, 180, 1, 180, aw::ui::SliderFormatDegrees);
    lock = makeControl<Checkbox>(target.get(), "Aim Lock", "lock", "Increase priority of latest target.");
    setChecked(*lock, false);
}

RageAimbotTab::~RageAimbotTab() = default;

float RageAimbotTab::GetFOV() {
    return fov->GetValue();
}

void RageAimbotTab::Update(aw::ui::ObjectUpdate& update) {
    backtracking->SetFlag(aw::ui::ObjectFlag::Hidden, futureAim->GetValue(), false);
    Tab::Update(update);
}
} // namespace aw::csgo::ui
