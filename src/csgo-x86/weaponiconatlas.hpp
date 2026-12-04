#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include <unordered_map>

namespace aw::csgo::mod {
struct WeaponIcon {
    gfx::ResourceRef<gfx::Texture> texture;
    int width = 0, height = 0;
};
class WeaponIconAtlas : public Module<WeaponIconAtlas> {
public:
    virtual WeaponIcon* GetIcon(gfx::RenderResources* resources, int item, bool large) = 0;
};
extern WeaponIconAtlas* g_weaponIconAtlas;
namespace impl {
class WeaponIconAtlas : public mod::WeaponIconAtlas {
public:
    ~WeaponIconAtlas() override;
    WeaponIcon* GetIcon(gfx::RenderResources* resources, int item, bool large) override;
protected:
    void LoadIcon(gfx::RenderResources* resources, int item, bool large);
    std::unordered_map<int, WeaponIcon> icons[2];
};
}
}
namespace aw {
template<> csgo::mod::WeaponIconAtlas* ModuleWithFactory<csgo::mod::WeaponIconAtlas>::CreateModule();
}
