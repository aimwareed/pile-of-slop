#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
using aw::ui::Combobox;
using aw::ui::Multibox;
using aw::ui::Slider;

namespace {
std::unique_ptr<aw::ui::ColorPicker> makeColorPicker(aw::ui::ObjectBase* parent, gfx::Color color) {
    auto picker = std::make_unique<aw::ui::ColorPicker>(parent);
    picker->SetValue(color);
    picker->SetDefault();
    return picker;
}
}

VisualsWorld::VisualsWorld(aw::ui::ObjectBase* parent) : Tab(parent) {
    camera = makeGroup(this, {16, 16, 296, 248}, "Camera");
    thirdPerson = makeControl<Checkbox>(camera.get(), "Third Person Enable", "thirdperson", "Enable third person view.");
    distance = makeControl<Slider>(camera.get(), "Third Person Distance", "thirdpersondist", "Distance of the camera.");
    distance->SetDefaultValue(150);
    distance->SetRange(0, 500, 1);
    fov = makeControl<Slider>(camera.get(), "View FOV", "fov", "Override the game field of view.");
    fov->SetDefaultValue(90);
    fov->SetRange(50, 120, 1);
    viewmodelFov = makeControl<Slider>(camera.get(), "Viewmodel FOV", "viewmodelfov", "Override the model field of view.");
    viewmodelFov->SetDefaultValue(54);
    viewmodelFov->SetRange(40, 90, 1);
    smoothGhost = makeControl<Checkbox>(camera.get(), "Smooth Ghost Model", "smoothghost", "Ignore fakelag effect on fake ghost model.");
    setChecked(*smoothGhost, false);

    materials = makeGroup(this, {16, automatic, 296, 248}, "Materials", "materials");
    walls = makeControl<Checkbox>(materials.get(), "Walls Color", "walls");
    wallsColor = makeColorPicker(walls.get(), {127, 127, 127, 255});
    staticProps = makeControl<Checkbox>(materials.get(), "Static Props Color", "staticprops");
    propsColor = makeColorPicker(staticProps.get(), {255, 255, 255, 127});
    skybox = makeControl<Combobox>(materials.get(), "Skybox", "skybox", "Change how the sky looks.");
    skybox->SetOptions({"Disabled", "Default", "cs_tibet", "embassy",
        "italy", "jungle", "office", "sky_cs15_daylight01_hdr",
        "sky_csgo_cloudy01", "sky_csgo_night02", "sky_csgo_night02b", "sky_day02_05_hdr",
        "sky_day02_05", "sky_dust", "vertigo_hdr", "vertigoblue_hdr",
        "vertigo", "vietnam"});
    skyColor = makeColorPicker(skybox.get(), {255, 255, 255, 255});

    helper = makeGroup(this, {328, 16, 296, 248}, "Helper");

    wallbang = makeControl<Multibox>(helper.get(), "Wallbang Info", "wallbanginfo", "Show penetrable space on walls.");
    wallDamage = makeControl<Checkbox>(wallbang.get(), "Damage", "dmg");
    setChecked(*wallDamage, false);
    wallCircle = makeControl<Checkbox>(wallbang.get(), "Circle", "circle");
    setChecked(*wallCircle, false);
    wallCrosshair = makeControl<Checkbox>(wallbang.get(), "Crosshair", "crosshair");
    setChecked(*wallCrosshair, false);

    outOfView = makeControl<Combobox>(helper.get(), "Out Of View", "outofview", "Display out of view enemies indicator.");
    outOfView->SetOptions({"Off", "Arrow", "Arrow + Info"});
    outOfView->SetDefaultValue(0);
    outOfViewScale = makeControl<Slider>(helper.get(), "Out Of View Scale", "outofviewscale",
        "Scale the positioning of indicators from screen center.");
    outOfViewScale->SetRange(10, 100, 1);
    outOfViewScale->SetDefaultValue(40);
    outOfViewScale->SetFormat(aw::ui::SliderFormatPercent);

    inferno = makeControl<Multibox>(helper.get(), "Inferno", "inferno", "Draw molotov covered inferno.");
    fireLocal = makeControl<Checkbox>(inferno.get(), "Local", "local");
    fireFriendly = makeControl<Checkbox>(inferno.get(), "Friendly", "friendly");
    fireEnemy = makeControl<Checkbox>(inferno.get(), "Enemy", "enemy");

    grenadeTracer = makeControl<Multibox>(helper.get(), "Grenade Tracer", "nadetracer", "Visualize predicted grenade trajectory.");
    tracerLocal = makeControl<Checkbox>(grenadeTracer.get(), "Local", "local");
    tracerLocalColor = makeColorPicker(tracerLocal.get(), {0, 255, 0, 255});
    tracerFriendly = makeControl<Checkbox>(grenadeTracer.get(), "Friendly", "friendly");
    tracerFriendlyColor = makeColorPicker(tracerFriendly.get(), {30, 154, 247, 255});
    tracerEnemy = makeControl<Checkbox>(grenadeTracer.get(), "Enemy", "enemy");
    tracerEnemyColor = makeColorPicker(tracerEnemy.get(), {240, 60, 30, 255});

    grenadeWarning = makeControl<Multibox>(helper.get(), "Grenade Warning", "nadewarning", "Show predicted explosion warning.");
    warnLocal = makeControl<Checkbox>(grenadeWarning.get(), "Local", "local");
    warnFriendly = makeControl<Checkbox>(grenadeWarning.get(), "Friendly", "friendly");
    warnEnemy = makeControl<Checkbox>(grenadeWarning.get(), "Enemy", "enemy");

    hitEffects = makeControl<Multibox>(helper.get(), "Hit Effects", "hiteffects", "Effects when hitting an enemy.");
    hitSound = makeControl<Checkbox>(hitEffects.get(), "Sound", "sound");
    hitMarker = makeControl<Checkbox>(hitEffects.get(), "Marker", "marker");
    damageIndicator = makeControl<Checkbox>(helper.get(), "Damage Indicator", "dmgindicator");

    bulletMode = makeControl<Combobox>(helper.get(), "Bullet Tracers Mode", "bullettracer", "Visualize bullet paths.");
    bulletMode->SetOptions({"Off", "Latest", "All"});
    bulletMode->SetDefaultValue(0);

    bulletFilter = makeControl<Multibox>(helper.get(), "Bullet Tracers Filter", "bullettracerfilter");
    bulletLocal = makeControl<Checkbox>(bulletFilter.get(), "Local", "local");
    bulletLocalColor = makeColorPicker(bulletLocal.get(), {0, 255, 0, 255});
    bulletFriendly = makeControl<Checkbox>(bulletFilter.get(), "Friendly", "friendly");
    bulletFriendlyColor = makeColorPicker(bulletFriendly.get(), {30, 154, 247, 255});
    bulletEnemy = makeControl<Checkbox>(bulletFilter.get(), "Enemy", "enemy");
    bulletEnemyColor = makeColorPicker(bulletEnemy.get(), {240, 60, 30, 255});
    sounds = makeControl<Checkbox>(helper.get(), "Sounds", "sounds", "Display audible sounds on screen.");
}
VisualsWorld::~VisualsWorld() = default;

void VisualsWorld::Update(aw::ui::ObjectUpdate& update) {
    bulletFilter->SetFlag(aw::ui::ObjectFlag::Hidden, bulletMode->GetValue() == 0, false);
    outOfViewScale->SetFlag(aw::ui::ObjectFlag::Hidden, outOfView->GetValue() == 0, false);
    Tab::Update(update);
}
}
