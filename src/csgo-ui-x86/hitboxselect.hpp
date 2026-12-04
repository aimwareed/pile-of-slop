#pragma once
#include "../aw-ui-x86/object.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <array>
#include <initializer_list>

namespace aw::csgo::sdk { struct StudioHitbox; }
namespace aw::csgo::ui {
enum class HitboxSelect : int { Head, Chest, Arms, Stomach, Pelvis, Thighs, Calves, Feet };
enum class HitboxFactor : int { Off = 0, First = 1 };

class HitboxSelection : public aw::ui::Object<HitboxSelection> {
public:
    static constexpr unsigned int typeId = 1016421772;
    explicit HitboxSelection(aw::ui::ObjectBase* parent);
    ~HitboxSelection() override;
    bool AllowVarHelper() override;
    static HitboxSelect FromStudio(int index, sdk::StudioHitbox* box);
    HitboxFactor GetHitboxFactor(HitboxSelect part);
    void Load(std::string_view value) override;
    void Reset() override;
    std::string Save() override;
    void SetDefaultValue(std::initializer_list<HitboxFactor> values);
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::array<gfx::ResourceRef<gfx::Texture>, 2> characters, masks;
    std::array<float, 8> hover{};
    std::array<HitboxFactor, 8> factors{HitboxFactor::First}, defaultFactors{HitboxFactor::First};
    std::array<float, 8> damage{50}, defaultDamage{50};
    int lastClicked = -1;
public:
    std::vector<std::string> legend;
    int character = 0;
    enum Mode { Factor, Toggle, Damage } mode = Factor;
private:
    float leftClickTime = 0, rightClickTime = 0;
    aw::ui::Rect slider{aw::ui::Rect::Uninitialized{}};
    int dragged = -1;
};
}
