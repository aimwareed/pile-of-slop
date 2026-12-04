#include "common_ui.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-ui-x86/activebinds.hpp"
#include "../aw-ui-x86/console.hpp"
#include "../csgo-hk-x86/gameevent.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/sdk_cvars.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"
#include "../csgo-ui-x86/menu_tabs.hpp"
#include "../csgo-ui-x86/wnd_main.hpp"
#include "../csgo-ui-x86/wnd_playerlist.hpp"
#include "../csgo-ui-x86/wnd_radar.hpp"
#include "../csgo-ui-x86/wnd_spec.hpp"

namespace aw {
template<> csgo::mod::CommonUI* ModuleWithFactory<csgo::mod::CommonUI>::CreateModule() {
    return new csgo::mod::impl::CommonUI();
}
}
namespace aw::csgo::mod {
std::unique_ptr<ui::MainWindow> g_menuMainWindow;
std::unique_ptr<ui::SpectatorWindow> g_menuSpectatorWindow;
std::unique_ptr<ui::RadarWindow> g_menuRadarWindow;
ui::Radar* g_menuRadar;
std::unique_ptr<ui::PlayerListWindow> g_menuPlayerList;
std::unique_ptr<aw::ui::Console> g_menuConsole;
std::unique_ptr<aw::ui::ActiveBindsWindow> g_menuBinds;
ui::LegitbotTab* g_menuLegitbot;
ui::LegitAimbotTab* g_menuLegitAimbot;
ui::LegitOtherTab* g_menuLegitOther;
ui::LegitSemirageTab* g_menuLegitSemirage;
ui::LegitTriggerbotTab* g_menuLegitTriggerbot;
ui::LegitWeaponTab* g_menuLegitWeapon;
ui::RagebotTab* g_menuRagebot;
ui::RageAccuracyTab* g_menuRageAccuracy;
ui::RageAimbotTab* g_menuRageAimbot;
ui::RageAntiAimTab* g_menuRageAntiAim;
ui::RageHitscanTab* g_menuRageHitscan;
ui::VisualsChams* g_menuVisualsChams;
ui::VisualsOther* g_menuVisualsOther;
ui::VisualsWorld* g_menuVisualsWorld;
ui::VisualsEspBuilder* g_menuVisualsEsp;
ui::MiscTab* g_menuMisc;
ui::MiscEnhancement* g_menuMiscEnhancement;
ui::MiscGeneral* g_menuMiscGeneral;
ui::MiscMovement* g_menuMiscMovement;

namespace impl {
CommonUI::CommonUI() : field8(0) {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, -1, CallbackFlags::Default, &CommonUI::OnInit);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &CommonUI::OnShutdown);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &CommonUI::OnFrame);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &CommonUI::OnGameEvent);
}

void CommonUI::OnInit(CommonInit&) {
    g_menuMainWindow = std::make_unique<ui::MainWindow>(g_ui);
    const auto& tabs = g_menuMainWindow->tabs;
    g_menuLegitbot = static_cast<ui::LegitbotTab*>(tabs[0].get());
    const auto& legit = g_menuLegitbot->tabs;
    g_menuLegitAimbot = static_cast<ui::LegitAimbotTab*>(legit[0].get());
    g_menuLegitOther = static_cast<ui::LegitOtherTab*>(legit[3].get());
    g_menuLegitSemirage = static_cast<ui::LegitSemirageTab*>(legit[4].get());
    g_menuLegitTriggerbot = static_cast<ui::LegitTriggerbotTab*>(legit[1].get());
    g_menuLegitWeapon = static_cast<ui::LegitWeaponTab*>(legit[2].get());
    g_menuRagebot = static_cast<ui::RagebotTab*>(tabs[1].get());
    const auto& rage = g_menuRagebot->tabs;
    g_menuRageAccuracy = static_cast<ui::RageAccuracyTab*>(rage[1].get());
    g_menuRageAimbot = static_cast<ui::RageAimbotTab*>(rage[0].get());
    g_menuRageAntiAim = static_cast<ui::RageAntiAimTab*>(rage[3].get());
    g_menuRageHitscan = static_cast<ui::RageHitscanTab*>(rage[2].get());
    g_menuVisuals = static_cast<ui::VisualsTab*>(tabs[2].get());
    g_menuVisualsChams = static_cast<ui::VisualsChams*>(g_menuVisuals->chams);
    g_menuVisualsOther = static_cast<ui::VisualsOther*>(g_menuVisuals->other);
    g_menuVisualsSkins = static_cast<ui::VisualsSkins*>(g_menuVisuals->skins);
    g_menuVisualsWorld = static_cast<ui::VisualsWorld*>(g_menuVisuals->world);
    g_menuVisualsEsp = static_cast<ui::VisualsEspBuilder*>(g_menuVisuals->overlay);
    g_menuMisc = static_cast<ui::MiscTab*>(tabs[3].get());
    const auto& misc = g_menuMisc->tabs;
    g_menuMiscEnhancement = static_cast<ui::MiscEnhancement*>(misc[2].get());
    g_menuMiscGeneral = static_cast<ui::MiscGeneral*>(misc[0].get());
    g_menuMiscMovement = static_cast<ui::MiscMovement*>(misc[1].get());

    g_menuSpectatorWindow = std::make_unique<ui::SpectatorWindow>(g_ui);
    g_menuRadarWindow = std::make_unique<ui::RadarWindow>(g_ui);
    g_menuRadar = g_menuRadarWindow->GetRadar();
    g_menuPlayerList = std::make_unique<ui::PlayerListWindow>(g_ui);
    g_menuConsole = std::make_unique<aw::ui::Console>(g_ui);
    g_menuBinds = std::make_unique<aw::ui::ActiveBindsWindow>(g_ui);
    auto* engine = sdk::EngineClient::Get();
    if (const char* map = engine->vtable->getLevelName(engine)) g_menuRadar->LoadMap(map);
}

void CommonUI::OnShutdown(CommonShutdown&) {
    g_menuMainWindow.reset();
    g_menuSpectatorWindow.reset();
    g_menuRadarWindow.reset();
    g_menuPlayerList.reset();
    g_menuConsole.reset();
    g_menuBinds.reset();
}

void CommonUI::OnFrame(gfx::RenderFrame&) {
    if (g_menuRagebot->IsMasterEnabled() && g_menuLegitbot->IsMasterEnabled()) {
        auto& disable = previousRage ? g_menuRagebot->master : g_menuLegitbot->master;
        disable->SetValue(false);
        disable->SetDefault();
    }
    previousLegit = g_menuLegitbot->IsMasterEnabled();
    previousRage = g_menuRagebot->IsMasterEnabled();

    auto inGame = [] {
        auto* engine = sdk::EngineClient::Get();
        return engine->vtable->isInGame(engine);
    };
    const bool misc = g_menuMisc->IsMasterEnabled();
    const bool visuals = g_menuVisuals->IsMasterEnabled();
    g_menuPlayerList->SetActive(g_menuMainWindow->IsActive() && misc && g_menuMiscGeneral->playerList->GetValue());
    g_menuSpectatorWindow->SetActive(misc && visuals && g_menuMiscGeneral->showSpectators->GetValue() && inGame());
    const bool radar = visuals && g_menuVisualsOther->radar->GetValue();
    g_menuRadarWindow->SetActive(radar && inGame());
    const bool changed = previousRadar != radar;
    previousRadar = radar;
    if (changed && !g_menuVisualsOther->antiObs->GetValue())
        sdk::cl_drawhud_force_radar->SetValue(radar ? -1 : 0);
    if (radar && g_menuVisualsOther->antiObs->GetValue()) sdk::cl_drawhud_force_radar->SetValue(0);
}

void CommonUI::OnGameEvent(hk::GameEvent& event) {
    constexpr unsigned int gameNewMap = 0x35df71f0; // CRC32("game_newmap")
    if (event.nameHash == gameNewMap) g_menuRadar->LoadMap(event.event->GetString("mapname", ""));
}
}
}
