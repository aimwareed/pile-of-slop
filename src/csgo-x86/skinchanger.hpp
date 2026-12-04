#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "skinchanger_interface.hpp"
#include <map>
#include <string_view>
#include <vector>

namespace aw::csgo::hk { struct ReadPacketEntities; }
namespace aw::gfx { struct RenderFrame; }
namespace aw::ui { struct RegisterCommands; struct ConfigSave; struct ConfigLoad; struct ConfigReset; }
namespace aw::csgo::ui { class VisualsSkins; class VisualsTab; }
namespace aw::csgo::sdk { class EconItemDefinition; class PaintKit; class StickerKit; }
namespace aw::csgo::mod {
namespace skinchanger {
enum class EconItemType : int { Unknown, Player, Weapon, Wearable };
struct EconItemDesignable {
    int catalogIndex;
    int field4;
    sdk::EconItemDefinition* definition;
    std::vector<sdk::PaintKit*> paints;
    std::vector<sdk::StickerKit*> stickers;
};
}
class SkinChanger : public Module<SkinChanger> {
public:
    virtual bool IsEnabled() = 0;
    virtual void ReloadHudIcons() = 0;
    virtual void ForceFullUpdate() = 0;
    virtual void AddSkin(int index, int paint, std::string_view wear, std::string_view seed,
                         std::string_view statTrak, std::string_view name, int* stickers) = 0;
    virtual void RemoveSkin(int index) = 0;
    virtual skinchanger::EconItemType GetItemDefinitionType(int index) = 0;
    virtual skinchanger::EconItemType GetItemDefinitionType(sdk::EconItemDefinition* definition) = 0;
    virtual std::vector<skinchanger::EconItemDesignable>& GetEconItemDesignableList() = 0;
};
extern SkinChanger* g_skinChanger;
}

namespace aw::csgo::mod {
extern ui::VisualsSkins* g_menuVisualsSkins;
extern ui::VisualsTab* g_menuVisuals;
namespace impl {
class SkinChanger : public mod::SkinChanger {
public:
    SkinChanger();
    bool IsEnabled() override;
    void ReloadHudIcons() override;
    void ForceFullUpdate() override;
    void AddSkin(int index, int paint, std::string_view wear, std::string_view seed,
                 std::string_view statTrak, std::string_view name, int* stickers) override;
    void RemoveSkin(int index) override;
    skinchanger::EconItemType GetItemDefinitionType(int index) override;
    skinchanger::EconItemType GetItemDefinitionType(sdk::EconItemDefinition* definition) override;
    std::vector<skinchanger::EconItemDesignable>& GetEconItemDesignableList() override;
protected:
    void Initialize();
    void AddToEconItemDesignable(sdk::EconItemDefinition* definition);
    void OnInit(CommonInit&);
    void OnReadPacketEntities(hk::ReadPacketEntities&);
    void OnRender(gfx::RenderFrame&);
    void OnRegisterCmds(aw::ui::RegisterCommands&);
    void OnConfigSave(aw::ui::ConfigSave&);
    void OnConfigLoad(aw::ui::ConfigLoad&);
    void OnConfigReset(aw::ui::ConfigReset&);
    void OnSkinAdd(std::vector<std::string>& args);
    void OnSkinClear(std::vector<std::string>& args);
private:
    std::byte fields8[8]{};
    std::map<int, skinchanger::EconItemType> types;
    std::vector<skinchanger::EconItemDesignable> designable;
    bool previouslyEnabled = false;
};
}
}
namespace aw {
template<> csgo::mod::SkinChanger* ModuleWithFactory<csgo::mod::SkinChanger>::CreateModule();
}
