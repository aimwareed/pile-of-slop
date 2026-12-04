#include "menu_pages.hpp"
#include "antiaimselect.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;

RageAntiAimTab::RageAntiAimTab(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("Anti-Aim", "antiaim");
    auto selection = [this](aw::ui::Groupbox* group, const char* key, int direction, float angle, float offset) {
        auto control = std::make_unique<AntiAimSelection>(group, this);
        control->SetName("", key);
        control->SetPos(16, 0);
        control->direction = direction;
        control->angle = control->defaultAngle = angle;
        control->style = control->defaultStyle = AntiAimStyle::Desync;
        control->rotation->SetDefaultValue(offset);
        return control;
    };
    baseGroup = makeGroup(this, {16, 16, 192, automatic}, "Base Direction");
    base = selection(baseGroup.get(), "base", 0, -170, -58);
    leftGroup = makeGroup(this, {224, 16, 192, automatic}, "Left Direction");
    left = selection(leftGroup.get(), "left", 1, 145, -58);
    rightGroup = makeGroup(this, {432, 16, 192, automatic}, "Right Direction");
    right = selection(rightGroup.get(), "right", 2, -145, 58);

    const int y = base->GetRect().h + 96;
    extra = makeGroup(this, {16, y, 192, automatic}, "Extra", "extra");
    fakeDuck = makeControl<aw::ui::Keybox>(extra.get(), "Fake Duck", "fakecrouchkey", "Higher shoot position on crouch.");
    exposeKey = makeControl<aw::ui::Keybox>(extra.get(), "Fake Expose Toggle", "exposefake", "Flick fake head on edge.");
    exposeType = makeControl<aw::ui::Combobox>(extra.get(), "Fake Expose Type", "exposetype", "Method of fake expose.");
    exposeType->SetOptions({"1s", "1.5s"});

    condition = makeGroup(this, {224, y, 192, automatic}, "Condition", "condition");
    autoDirection = makeControl<aw::ui::Multibox>(condition.get(), "Auto Direction", "autodir");
    atEdges = makeControl<Checkbox>(autoDirection.get(), "At Edges", "edges", "Left / Right Direction on edges.");
    setChecked(*atEdges, true);
    atTargets = makeControl<Checkbox>(autoDirection.get(), "At Targets", "targets", "Face nearby enemies direction.");
    setChecked(*atTargets, true);
    disable = std::make_unique<aw::ui::Multibox>(condition.get());
    disable->SetName("Disable Conditions");
    use = makeControl<Checkbox>(disable.get(), "On Use", "use", "Disable when pressing Use-key.");
    setChecked(*use, true);
    knife = makeControl<Checkbox>(disable.get(), "On Knife", "knife", "Disable when holding knife.");
    setChecked(*knife, true);
    grenade = makeControl<Checkbox>(disable.get(), "On Grenade", "grenade", "Disable when holding grenade.");
    setChecked(*grenade, true);
    freezeTime = makeControl<Checkbox>(disable.get(), "During Freeze Time", "freezetime", "Disable during freeze times.");
    setChecked(*freezeTime, false);

    advanced = makeGroup(this, {432, y, 192, automatic}, "Advanced", "advanced");
    roll = makeControl<Checkbox>(advanced.get(), "Roll Angle", "roll", "Extend desync range.");
    setChecked(*roll, false);
    pitch = makeControl<aw::ui::Combobox>(advanced.get(), "Pitch Angle", "pitch");
    pitch->SetOptions({"Off", "89°", "0°", "180° (Untrusted)"});
    pitch->SetDefaultValue(1);
    antiResolver = makeControl<Checkbox>(advanced.get(), "Anti-Resolver", "antiresolver", "Change anti-aim on enemy fire.");
    setChecked(*antiResolver, false);
}
RageAntiAimTab::~RageAntiAimTab() = default;

float RageAntiAimTab::GetPitch(float input) {
    switch (pitch->GetValue()) {
    case 1: return 89;
    case 2: return 0;
    case 3: return 180;
    default: return input;
    }
}

float RageAntiAimTab::GetRoll() {
    return roll->GetValue() ? 45.0f : 0.0f;
}

void RageAntiAimTab::Update(aw::ui::ObjectUpdate& update) {
    const bool disabled = antiResolver->GetValue() || !atEdges->GetValue();
    left->SetFlag(aw::ui::ObjectFlag::Disabled, disabled, false);
    right->SetFlag(aw::ui::ObjectFlag::Disabled, disabled, false);
    base->SetFlag(aw::ui::ObjectFlag::Disabled, antiResolver->GetValue(), false);
    Tab::Update(update);
}
}
