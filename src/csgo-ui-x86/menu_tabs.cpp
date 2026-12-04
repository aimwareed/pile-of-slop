#include "menu_tabs.hpp"
#include "menu_pages.hpp"

namespace aw::csgo::ui {
LegitbotTab::LegitbotTab(aw::ui::ObjectBase* parent) : TabNavigationBase(parent) {
    tabs.push_back(std::make_unique<LegitAimbotTab>(navigation.get()));
    tabs.push_back(std::make_unique<LegitTriggerbotTab>(navigation.get()));
    tabs.push_back(std::make_unique<LegitWeaponTab>(navigation.get()));
    tabs.push_back(std::make_unique<LegitOtherTab>(navigation.get()));
    tabs.push_back(std::make_unique<LegitSemirageTab>(navigation.get()));
    AddMasterSwitch();
    master->SetValue(true);
    master->SetDefault();
}
LegitbotTab::~LegitbotTab() = default;

RagebotTab::RagebotTab(aw::ui::ObjectBase* parent) : TabNavigationBase(parent) {
    tabs.push_back(std::make_unique<RageAimbotTab>(navigation.get()));
    tabs.push_back(std::make_unique<RageAccuracyTab>(navigation.get()));
    tabs.push_back(std::make_unique<RageHitscanTab>(navigation.get()));
    tabs.push_back(std::make_unique<RageAntiAimTab>(navigation.get()));
    AddMasterSwitch();
    master->SetValue(false);
    master->SetDefault();
}
RagebotTab::~RagebotTab() = default;

VisualsTab::VisualsTab(aw::ui::ObjectBase* parent) : TabNavigationBase(parent) {
    AddMasterSwitch();
    master->SetValue(true);
    master->SetDefault();
    auto add = [&](std::unique_ptr<aw::ui::Tab> tab, const char* name, const char* key) {
        tabs.push_back(std::move(tab));
        tabs.back()->SetName(name, key);
        return tabs.back().get();
    };
    overlay = add(std::make_unique<VisualsEspBuilder>(navigation.get()), "Overlay", "overlay");
    chams = add(std::make_unique<VisualsChams>(navigation.get()), "Chams", "chams");
    world = add(std::make_unique<VisualsWorld>(navigation.get()), "World", "world");
    skins = add(std::make_unique<VisualsSkins>(navigation.get()), "Skins", "skins");
    other = add(std::make_unique<VisualsOther>(navigation.get()), "Other", "other");
}
VisualsTab::~VisualsTab() = default;

MiscTab::MiscTab(aw::ui::ObjectBase* parent) : TabNavigationBase(parent) {
    tabs.push_back(std::make_unique<MiscGeneral>(navigation.get()));
    tabs.push_back(std::make_unique<MiscMovement>(navigation.get()));
    tabs.push_back(std::make_unique<MiscEnhancement>(navigation.get()));
    AddMasterSwitch();
    master->SetValue(true);
    master->SetDefault();
}
MiscTab::~MiscTab() = default;
} // namespace aw::csgo::ui
