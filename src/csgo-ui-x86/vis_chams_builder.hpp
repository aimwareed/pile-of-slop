#pragma once
#include "../aw-ui-x86/groupbox.hpp"
#include "../aw-gfx-x86/color.hpp"
#include <memory>

namespace aw::ui { class Checkbox; class ColorPicker; class Combobox; class Multibox; }
namespace aw::csgo::mod::impl { class ModelChams; }
namespace aw::csgo::ui {
enum class ChamsEntityType : int { Player, Weapon, Attachment, Other };
enum class ChamsGlowType : int { Off, Color, Health };
enum class ChamsMaterialType : int { Off, Flat, Color, Metallic, Glow, Pearlescent, Bubble, Textured, Invisible, Wireframe = 100 };

class VisualsChamsBuilder : public aw::ui::Groupbox {
    friend class mod::impl::ModelChams;
public:
    VisualsChamsBuilder(aw::ui::ObjectBase* parent, ChamsEntityType type);
    ~VisualsChamsBuilder() override;
    bool IsEnabled();
    ChamsGlowType GetGlow();
    ChamsMaterialType GetOccluded();
    ChamsMaterialType GetOverlay();
    ChamsMaterialType GetVisible();
    void SetDefaultColors(gfx::Color occluded, gfx::Color visible, gfx::Color overlay);
    void SetDefaultGlow(ChamsGlowType type, gfx::Color color);
    void SetDefaultMaterials(ChamsMaterialType occluded, ChamsMaterialType visible, ChamsMaterialType overlay);
    void SetGlowDisabled();
    void UpdateGlowColorOptions();
private:
    std::unique_ptr<aw::ui::Combobox> occluded;
    std::unique_ptr<aw::ui::ColorPicker> occludedColor;
    std::unique_ptr<aw::ui::Combobox> visible;
    std::unique_ptr<aw::ui::ColorPicker> visibleColor;
    std::unique_ptr<aw::ui::Multibox> overlay;
    std::unique_ptr<aw::ui::Checkbox> wireframe;
    std::unique_ptr<aw::ui::ColorPicker> wireframeColor;
    std::unique_ptr<aw::ui::Checkbox> glow;
    std::unique_ptr<aw::ui::ColorPicker> glowColor;
    std::unique_ptr<aw::ui::Checkbox> health;
    std::unique_ptr<aw::ui::ColorPicker> lowHealth, highHealth;
    int field208 = -1;
};
}
