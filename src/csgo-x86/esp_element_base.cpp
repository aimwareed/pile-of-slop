#include "esp_element_base.hpp"
#include "weaponiconatlas.hpp"
#include "../csgo-sdk-x86/itemsystem.hpp"
#include <algorithm>
#include <cstdlib>

namespace aw::csgo::mod {
extern WeaponIconAtlas* g_weaponIconAtlas;
extern gfx::RenderResources* g_renderResources;

EspAnchorPicker::EspAnchorPicker(aw::ui::ObjectBase* parent) : Object(parent) {
    SetShortName("anchor");
    SetFlag(aw::ui::ObjectFlag::Hidden, true, false);
}
void EspAnchorPicker::Update(aw::ui::ObjectUpdate&) {}
std::string EspAnchorPicker::Save() { return std::to_string(static_cast<int>(value)); }
void EspAnchorPicker::Load(std::string_view text) {
    value = static_cast<cheat::EspPosition>(std::clamp(std::atoi(text.data()), 0, 4));
}
void EspAnchorPicker::Reset() { value = defaultValue; }
bool EspAnchorPicker::AllowVarHelper() { return false; }

EspElementBase::EspElementBase(EspEntityBase* owner) : bounds(aw::ui::Rect::Uninitialized{}), owner(owner) {}
EspElementBase::~EspElementBase() = default;
cheat::EspPosition EspElementBase::GetAnchor() { return anchor ? anchor->value : cheat::EspPosition::Center; }
EspAnchorPicker* EspElementBase::GetAnchorPicker() { return anchor.get(); }
gfx::Color EspElementBase::GetColor() { return colors.front()->GetValue(); }
void EspElementBase::SetAnchor(aw::ui::ObjectBase* parent, cheat::EspPosition position) {
    anchor = std::make_unique<EspAnchorPicker>(parent);
    anchor->value = anchor->defaultValue = position;
}
void EspElementBase::AddColor(aw::ui::ObjectBase* parent, std::size_t index, gfx::Color color, const char* key) {
    if (index >= colors.size()) colors.resize(index + 1);
    auto& picker = colors[index];
    picker = std::make_unique<aw::ui::ColorPicker>(parent);
    picker->SetValue(color);
    picker->SetDefault();
    picker->SetName("", key);
}
void EspElementBase::DrawWeapon(EspBuilder& builder, int item, cheat::EspPosition position, bool icon,
                                gfx::Color color, bool large) {
    if (icon) {
        auto* image = g_weaponIconAtlas->GetIcon(g_renderResources, item, item == 55 || large);
        if (image && image->texture)
            builder.DrawIcon(image->texture.Get(), image->width, image->height, position, color);
        return;
    }
    auto* def = sdk::GetItemSystem()->GetItemDefinitionByIndex(item);
    if (!def || !def->name) return;
    const char* name = def->name;
    std::string label(name + (*name == 'W' || *name == 'w' ? 7 : 5));
    std::replace(label.begin(), label.end(), '_', ' ');
    builder.DrawText(label.c_str(), position, color, cheat::EspFont::Small);
}
}
