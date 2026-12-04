#include "wnd_main.hpp"
#include "csgo_ui_rsrc_data.hpp"
#include "menu_tabs.hpp"
#include "../aw-gfx-x86/renderresources.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/resources.hpp"
#include "../aw-ui-x86/settingstab.hpp"

namespace aw::csgo::ui {
MainWindow::MainWindow(aw::ui::Context* context) : Window(context) {
    SetName("", "menu");
    SetFlag(aw::ui::ObjectFlag::OmitFromFullName, true, false);
    SetRect(200, 200, 800, 600);
    SetFooterLeft("\xff\x01\x02V5.1.13\xff\x01\x03 for Counter-Strike: Global Offensive");
    SetFooterRight("aimware.pl");
    SetIcon(context->resources->logo, 1.5f);
    SetOpenKey(static_cast<aw::hk::Button>(45));
    EnableSearchbar();
    search->editor.hint = "Search features";
    if (!headerTabs) headerTabs = std::make_unique<aw::ui::component::WindowTablist>(this);

    auto* textures = context->resources->renderResources;
    auto add = [&](std::unique_ptr<aw::ui::Tab> tab, const char* label, const char* key, rsrc::Resource& image) {
        tabs.push_back(std::move(tab));
        tabs.back()->SetName(label, key);
        tabs.back()->SetIcon(textures->LoadTexture(&image, 3), 1.0f);
    };
    add(std::make_unique<LegitbotTab>(this), "Legitbot", "lbot", rsrc::csgo_ui_rsrc_tab_legitbot_png);
    add(std::make_unique<RagebotTab>(this), "Ragebot", "rbot", rsrc::csgo_ui_rsrc_tab_ragebot_png);
    add(std::make_unique<VisualsTab>(this), "Visuals", "esp", rsrc::csgo_ui_rsrc_tab_visuals_png);
    add(std::make_unique<MiscTab>(this), "Misc", "misc", rsrc::csgo_ui_rsrc_tab_misc_png);
    tabs.push_back(std::make_unique<aw::ui::SettingsTab>(this));
}
MainWindow::~MainWindow() = default;
} // namespace aw::csgo::ui
