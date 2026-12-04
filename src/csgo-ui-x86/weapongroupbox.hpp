#pragma once
#include "weaponentry.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <array>
#include <memory>

namespace aw::rsrc { struct Resource; }
namespace aw::csgo::sdk { class WeaponCSBase; }
namespace aw::csgo::ui {
extern std::vector<const char*> WeaponTypeName, WeaponTypeShortName;

class WeaponGroupbox : public aw::ui::Groupbox {
public:
    explicit WeaponGroupbox(aw::ui::ObjectBase* parent);
    ~WeaponGroupbox() override;
    static WeaponType FromCSWeapon(sdk::WeaponCSBase* weapon);
    std::vector<aw::ui::ObjectBase*>& GetChildren();
    void Load(std::string_view value) override;
    void Reset() override;
    std::string Save() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    void UpdateWeapon(WeaponType weapon);
protected:
    gfx::ResourceRef<gfx::Texture> LoadJPEGWithAlpha(gfx::RenderResources* resources,
                                                    rsrc::Resource* asset, unsigned int levels);
    std::array<gfx::ResourceRef<gfx::Texture>, 12> icons;
    std::array<float, 12> rowHover{};
    float buttonHover = 0;
    bool open = false;
    float openAmount = 0;
    bool closeOnUpdate = false;
public:
    bool includeKnife = false;
    WeaponType selected = Shared, defaultCategory = Shared, effectiveCategory = Shared;
protected:
    WeaponType previousWeapon = Shared, currentWeapon = Shared;
    std::vector<std::unique_ptr<WeaponEntry>> entries;
};
} // namespace aw::csgo::ui
