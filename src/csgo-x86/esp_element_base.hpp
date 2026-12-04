#pragma once
#include "esp_builder.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include <memory>

namespace aw::csgo::mod {
class EspEntityBase;

class EspAnchorPicker : public aw::ui::Object<EspAnchorPicker> {
public:
    static constexpr unsigned typeId = 613024140;
    explicit EspAnchorPicker(aw::ui::ObjectBase* parent);
    ~EspAnchorPicker() override = default;
    void Update(aw::ui::ObjectUpdate&) override;
    std::string Save() override;
    void Load(std::string_view text) override;
    void Reset() override;
    bool AllowVarHelper() override;
    cheat::EspPosition value, defaultValue;
};

class EspElementBase {
public:
    explicit EspElementBase(EspEntityBase* owner);
    virtual ~EspElementBase();
    virtual void Render(EspBuilder& builder) = 0;
    virtual bool IsEnabled() = 0;
    cheat::EspPosition GetAnchor();
    EspAnchorPicker* GetAnchorPicker();
    gfx::Color GetColor();

    // Screen-space rectangle used by the preview to select and move elements.
    aw::ui::Rect bounds;
protected:
    void DrawWeapon(EspBuilder& builder, int item, cheat::EspPosition position, bool icon, gfx::Color color, bool large);
    void SetAnchor(aw::ui::ObjectBase* parent, cheat::EspPosition position);
    void AddColor(aw::ui::ObjectBase* parent, std::size_t index, gfx::Color color, const char* key);
    EspEntityBase* owner;
    std::unique_ptr<EspAnchorPicker> anchor;
    std::vector<std::unique_ptr<aw::ui::ColorPicker>> colors;
};
}
