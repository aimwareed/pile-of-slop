#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/slider.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Slider;

LegitOtherTab::LegitOtherTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Other");
    movement = makeGroup(this, {16, 16, 296, automatic}, "Movement", "movement");
    walkCustom = makeControl<Checkbox>(movement.get(), "Walk Speed Customization", "walkcustom",
                                       "Enable walk speed modifications.");
    setChecked(*walkCustom, false);
    walkSpeed = makeControl<Slider>(movement.get(), "Walk Speed", "walkspeed", "Modify walk speed with this amount.");
    walkSpeed->SetRange(75, 135, 1);
    walkSpeed->SetDefaultValue(135);
    quickStop = makeControl<Checkbox>(movement.get(), "Quick Stop", "quickstop", "Makes you stop faster by counter strafing.");
    setChecked(*quickStop, false);

    extra = makeGroup(this, {328, 16, 296, automatic}, "Extra", "extra");
    backtrack = makeControl<Slider>(extra.get(), "Backtrack Time", "backtrack", "How many positions in the past are allowed.");
    backtrack->SetRange(0, 400, 5);
    backtrack->SetFormat(aw::ui::SliderFormatMilliseconds);
    backtrack->SetDefaultValue(35);
    knifeTrigger = makeControl<Checkbox>(extra.get(), "Knife Triggerbot", "knifetrigger", "Enable knife triggerbot.");
    setChecked(*knifeTrigger, false);
}
LegitOtherTab::~LegitOtherTab() = default;
}
