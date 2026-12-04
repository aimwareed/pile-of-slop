#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Combobox;
using aw::ui::Multibox;
using aw::ui::Slider;

VisualsOther::VisualsOther(aw::ui::ObjectBase* parent) : Tab(parent) {
    extra = makeGroup(this, {16, 16, 296, 248}, "Extra");
    radar = makeControl<Checkbox>(extra.get(), "Radar", "radar", "Display custom radar.");
    radarRange = makeControl<Slider>(extra.get(), "Radar Range", "radardist", "Set radar range.");
    radarRange->SetRange(100, 10000, 25);
    radarRange->SetDefaultValue(1000);
    radarAlpha = makeControl<Slider>(extra.get(), "Radar Transparency", "radaralpha", "Set radar transpareny.");
    radarAlpha->SetRange(1, 255, 1);
    radarAlpha->SetDefaultValue(255);

    auto red = [](aw::ui::ObjectBase* owner) {
        auto picker = std::make_unique<aw::ui::ColorPicker>(owner);
        picker->SetValue({255, 0, 0, 255});
        picker->SetDefault();
        return picker;
    };
    crosshair = makeControl<Checkbox>(extra.get(), "Crosshair", "crosshair", "Display custom crosshair.");
    crosshairColor = red(crosshair.get());
    recoilCrosshair = makeControl<Combobox>(extra.get(), "Crosshair Recoil", "recoilcrosshair",
                                            "Draws the spot where your shots will go.");
    recoilCrosshair->SetOptions({"Off", "Line", "Fade", "Hit Chance"});
    recoilColor = red(recoilCrosshair.get());
    antiObs = makeControl<Checkbox>(extra.get(), "Anti-OBS", "antiobs", "Hide visuals from screen recorder.");
    antiScreenshot = makeControl<Checkbox>(extra.get(), "Anti-Screenshot", "antiscreenshot", "Hide visuals from screenshots.");
    preserveKillfeed = makeControl<Checkbox>(extra.get(), "Preserve Killfeed", "killfeed", "Preserve the killfeed.");

    effects = makeGroup(this, {328, 16, 296, automatic}, "Effects");
    removal = std::make_unique<Multibox>(effects.get());
    removal->SetName("Effects Removal");
    removal->SetDescription("Disable selected effects.");
    noFlash = makeControl<Checkbox>(removal.get(), "No Flash", "noflash");
    noSmoke = makeControl<Checkbox>(removal.get(), "No Smoke", "nosmoke");
    noRecoil = makeControl<Checkbox>(removal.get(), "No Recoil", "norecoil");
    noScope = makeControl<Checkbox>(removal.get(), "No Scope", "noscope");
    noScopeOverlay = makeControl<Checkbox>(removal.get(), "No Scope Overlay", "noscopeoverlay");
    noScopeDirt = makeControl<Checkbox>(removal.get(), "No Scope Dirt", "noscopedirt");
    noSky = makeControl<Checkbox>(removal.get(), "No Sky", "nosky");
    noFog = makeControl<Checkbox>(removal.get(), "No Fog", "nofog");
    noPostProcess = makeControl<Checkbox>(removal.get(), "No Post Processing", "nopostprocess");

    performance = makeGroup(this, {328, automatic, 296, automatic}, "Performance");
    performanceOptions = std::make_unique<Multibox>(performance.get());
    performanceOptions->SetName("Performance Options");
    performanceOptions->SetDescription("Various options to improve game performance.");
    noTeammates = makeControl<Checkbox>(performanceOptions.get(), "No Render For Teammates", "norenderteam");
    noEnemies = makeControl<Checkbox>(performanceOptions.get(), "No Render For Enemies", "norenderenemy");
    noWeapons = makeControl<Checkbox>(performanceOptions.get(), "No Render For Weapons", "norenderweapon");
    noRagdolls = makeControl<Checkbox>(performanceOptions.get(), "No Render For Ragdolls", "norenderdead");
    disableFarModels = makeControl<Checkbox>(performanceOptions.get(), "Disable Far Models", "disablefarmodels");
    setChecked(*disableFarModels, true);

    other = makeGroup(this, {328, automatic, 296, automatic}, "Other");
    sharedEsp = makeControl<Combobox>(other.get(), "Shared ESP", "sharedesp", "Share ESP information to other AIMWARE users.");
    sharedEsp->SetOptions({"Off", "Shared with Team", "Shared with All"});
}
VisualsOther::~VisualsOther() = default;
void VisualsOther::Update(aw::ui::ObjectUpdate& update) {
    radarRange->SetFlag(aw::ui::ObjectFlag::Hidden, !radar->GetValue(), false);
    radarAlpha->SetFlag(aw::ui::ObjectFlag::Hidden, !radar->GetValue(), false);
    Tab::Update(update);
}
}
