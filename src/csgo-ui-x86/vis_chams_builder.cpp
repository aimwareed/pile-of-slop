#include "vis_chams_builder.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"

namespace aw::csgo::ui {
using aw::ui::Checkbox;
using aw::ui::ColorPicker;
using aw::ui::Combobox;
using aw::ui::ObjectFlag;

namespace {
void setDefaultColor(ColorPicker& picker, gfx::Color color) {
    picker.SetValue(color);
    picker.SetDefault();
}
}

bool VisualsChamsBuilder::IsEnabled() {
    return occluded->GetValue() || visible->GetValue() || wireframe->GetValue();
}

VisualsChamsBuilder::VisualsChamsBuilder(aw::ui::ObjectBase* parent, ChamsEntityType type) : Groupbox(parent) {
    SetWidth(376);
    SetHeight(88);
    std::vector<std::string> materials{"Off", "Flat", "Color", "Metallic", "Glow", "Pearlescent", "Bubble"};
    occluded = std::make_unique<Combobox>(this);
    occluded->SetRect(0, 0, 90, automatic);
    occluded->SetName("Occluded", "occluded");
    occluded->SetOptions(materials);
    occluded->SetFlag(ObjectFlag::DisableVarHelper, true, false);
    occludedColor = std::make_unique<ColorPicker>(occluded.get());
    occludedColor->SetPosY(0);

    materials.emplace_back("Textured");
    materials.emplace_back("Invisible");
    visible = std::make_unique<Combobox>(this);
    visible->SetRect(106, 0, 90, automatic);
    visible->SetName("Visible", "visible");
    visible->SetOptions(materials);
    visible->SetFlag(ObjectFlag::DisableVarHelper, true, false);
    visibleColor = std::make_unique<ColorPicker>(visible.get());
    visibleColor->SetPosY(0);

    overlay = std::make_unique<aw::ui::Multibox>(this);
    overlay->SetRect(212, 0, 132, automatic);
    overlay->SetName("Overlay", "overlay");
    overlay->SetFlag(ObjectFlag::DisableVarHelper, true, false);
    wireframe = std::make_unique<Checkbox>(overlay.get());
    wireframe->SetName("Wireframe", "wireframe");
    wireframeColor = std::make_unique<ColorPicker>(wireframe.get());
    glow = std::make_unique<Checkbox>(overlay.get());
    glow->SetName("Glow", "glow");
    if (type == ChamsEntityType::Player) {
        health = std::make_unique<Checkbox>(overlay.get());
        health->SetName("Health", "glowhealth");
        highHealth = std::make_unique<ColorPicker>(health.get());
        highHealth->SetName("", "healthclr2");
        setDefaultColor(*highHealth, {0, 255, 0, 255});
        lowHealth = std::make_unique<ColorPicker>(health.get());
        lowHealth->SetName("", "healthclr1");
        setDefaultColor(*lowHealth, {255, 0, 0, 255});
    }
    glowColor = std::make_unique<ColorPicker>(glow.get());
}
VisualsChamsBuilder::~VisualsChamsBuilder() = default;

ChamsGlowType VisualsChamsBuilder::GetGlow() {
    if (health && health->GetValue()) return ChamsGlowType::Health;
    return glow->GetValue() ? ChamsGlowType::Color : ChamsGlowType::Off;
}
ChamsMaterialType VisualsChamsBuilder::GetOccluded() { return static_cast<ChamsMaterialType>(occluded->GetValue()); }
ChamsMaterialType VisualsChamsBuilder::GetVisible() { return static_cast<ChamsMaterialType>(visible->GetValue()); }
ChamsMaterialType VisualsChamsBuilder::GetOverlay() {
    return wireframe->GetValue() ? ChamsMaterialType::Wireframe : ChamsMaterialType::Off;
}
void VisualsChamsBuilder::SetDefaultColors(gfx::Color behind, gfx::Color front, gfx::Color line) {
    setDefaultColor(*occludedColor, behind);
    setDefaultColor(*visibleColor, front);
    setDefaultColor(*wireframeColor, line);
}
void VisualsChamsBuilder::SetDefaultGlow(ChamsGlowType type, gfx::Color color) {
    detail::setChecked(*glow, type == ChamsGlowType::Color);
    setDefaultColor(*glowColor, color);
}
void VisualsChamsBuilder::SetDefaultMaterials(ChamsMaterialType behind, ChamsMaterialType front, ChamsMaterialType layer) {
    occluded->SetDefaultValue(static_cast<int>(behind));
    visible->SetDefaultValue(static_cast<int>(front));
    if (layer == ChamsMaterialType::Off || layer == ChamsMaterialType::Wireframe)
        detail::setChecked(*wireframe, layer == ChamsMaterialType::Wireframe);
}
void VisualsChamsBuilder::SetGlowDisabled() {
    glow->SetFlag(ObjectFlag::Hidden, true, false);
    if (health) health->SetFlag(ObjectFlag::Hidden, true, false);
}
void VisualsChamsBuilder::UpdateGlowColorOptions() {
    glow->SetFlag(ObjectFlag::Disabled, health && health->GetValue(), false);
}
}
