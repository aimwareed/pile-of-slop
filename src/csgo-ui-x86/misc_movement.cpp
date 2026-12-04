#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include <fmt/format.h>

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Combobox;
using aw::ui::Keybox;
using aw::ui::Slider;

void SliderFormatMultipler(Slider* slider, char* buffer) {
    auto result = fmt::format_to_n(buffer, 127, "{:.1f} x", slider->GetValue());
    *result.out = '\0';
}

MiscMovement::MiscMovement(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Movement");
    jump = makeGroup(this, {16, 16, 296, 360}, "Jump");
    autoJump = makeControl<Combobox>(jump.get(), "Auto Jump", "autojump", "Select auto jump mode for bunnyhopping.");
    autoJump->SetOptions({"Off", "Perfect", "Legit"});
    autoJump->SetDefaultValue(1);
    edgeJump = makeControl<Keybox>(jump.get(), "Edge Jump", "edgejump", "Jump right before falling of an edge.");
    duckJump = makeControl<Checkbox>(jump.get(), "Duck Jump", "duckjump", "Reach higher by crouching while jumping.");
    autoJumpBug = makeControl<Keybox>(jump.get(), "Auto Jump-Bug", "autojumpbug", "No fall damage when landing from certain height.");

    other = makeGroup(this, {16, automatic, 296, 360}, "Other");
    fastDuck = makeControl<Checkbox>(other.get(), "Fast Duck", "fastduck", "Exploit movement code to crouch quicker.");
    slideWalk = makeControl<Checkbox>(other.get(), "Slide Walk", "slidewalk", "Glitch animation to appear as sliding.");
    autoThrow = makeGroup(this, {16, automatic, 296, 360}, "Auto Throw");
    throwEnabled = makeControl<Checkbox>(autoThrow.get(), "Enable", "autothrow", "Automatically throw grenades/incendiary.");
    grenadeDistance = makeControl<Slider>(autoThrow.get(), "Grenade Distance", "autothrowgrenade",
                                          "Distance from the target to autothrow the grenade.");
    grenadeDistance->SetDefaultValue(2);
    grenadeDistance->SetRange(0, 10, 0.5f);
    incendiaryDistance = makeControl<Slider>(autoThrow.get(), "Incendiary Distance", "autothrowincendiary",
                                             "Distance from the target to autothrow the incendiary.");
    incendiaryDistance->SetDefaultValue(4);
    incendiaryDistance->SetRange(0, 10, 0.5f);

    strafe = makeGroup(this, {328, 16, 296, 248}, "Auto Strafer", "strafe");
    strafeEnabled = makeControl<Checkbox>(strafe.get(), "Enable", "enable", "Enable autostrafer to gain more speed.");
    airStrafe = makeControl<Checkbox>(strafe.get(), "Air Strafe", "air", "Increases forward speed while jumping.");
    setChecked(*airStrafe, true);
    circleStrafe = makeControl<Keybox>(strafe.get(), "Circle Strafe", "circle", "Strafe in circles when pressing a key.");
    snakeStrafe = makeControl<Keybox>(strafe.get(), "Snake Strafe", "snake", "Strafe like a snake when pressing a key.");
    wasdStrafe = makeControl<Checkbox>(strafe.get(), "WASD Strafe", "wasd", "Autostrafe in direction of pressed movement keys.");
    strafeMode = makeControl<Combobox>(strafe.get(), "Strafe Mode", "mode", "Select style of autostrafing.");
    strafeMode->SetOptions({"Silent", "Normal", "Sideways", "W-Only", "Mouse"});
    strafeLimit = makeControl<Slider>(strafe.get(), "Strafe Limit", "limit", "Prefer quicker turns over keeping speed.");
    strafeLimit->SetRange(1, 10, 0.1f);
    strafeLimit->SetDefaultValue(2);
    strafeLimit->SetFormat(SliderFormatMultipler);
    disableOnNade = makeControl<Checkbox>(strafe.get(), "Disable On Nade", "disablenade", "Disable autostrafer when holding nade.");
    setChecked(*disableOnNade, true);

    speedBurst = makeGroup(this, {328, automatic, 296, 360}, "Speed Burst", "speedburst");
    burstEnabled = makeControl<Checkbox>(speedBurst.get(), "Enable", "enable", "Enable the speed");
    setChecked(*burstEnabled, false);
    burstKey = makeControl<Keybox>(speedBurst.get(), "Key", "key", "Key to activate the speed");
    burstKey->SetValue(static_cast<aw::hk::Button>('E'));
    burstKey->SetDefault();
    burstIndicator = makeControl<Checkbox>(speedBurst.get(), "Indicator", "indicator", "Show indicator");
    setChecked(*burstIndicator, false);
}
MiscMovement::~MiscMovement() = default;
}
