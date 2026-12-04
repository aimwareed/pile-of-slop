#include "settingstab.hpp"
#include "advancedtab.hpp"
#include "configurationtab.hpp"
#include "context.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "ui_rsrc_data.hpp"
#include "../aw-gfx-x86/renderresources.hpp"

namespace aw::ui {
SettingsTab::SettingsTab(ObjectBase* parent) : TabNavigationBase(parent) {
    SetName("Settings");
    SetIcon(context->resources->renderResources->LoadTexture(&rsrc::ui_rsrc_tab_settings_png, 3), 1.0f);
    tabs.push_back(std::make_unique<ConfigurationTab>(navigation.get()));
    SettingsNavTabs nav;
    nav.settings = this;
    GetModuleSystem()->RunCallbacks(nav);
    tabs.push_back(std::make_unique<ThemeTab>(navigation.get()));
    auto advanced = std::make_unique<AdvancedTab>(navigation.get());
    SettingsAdvancedTab event;
    event.tab = advanced.get();
    tabs.push_back(std::move(advanced));
    GetModuleSystem()->RunCallbacks(event);
}
SettingsTab::~SettingsTab() = default;
} // namespace aw::ui
