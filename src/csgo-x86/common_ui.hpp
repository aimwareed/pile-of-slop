#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include <memory>

namespace aw::gfx { struct RenderFrame; }
namespace aw::ui { class Context; class Console; class ActiveBindsWindow; }
namespace aw::csgo::hk { struct GameEvent; }
namespace aw::csgo::ui {
class MainWindow; class SpectatorWindow; class RadarWindow; class Radar; class PlayerListWindow;
class LegitbotTab; class LegitAimbotTab; class LegitOtherTab; class LegitSemirageTab; class LegitTriggerbotTab; class LegitWeaponTab;
class RagebotTab; class RageAccuracyTab; class RageAimbotTab; class RageAntiAimTab; class RageHitscanTab;
class VisualsTab; class VisualsChams; class VisualsOther; class VisualsSkins; class VisualsWorld; class VisualsEspBuilder;
class MiscTab; class MiscEnhancement; class MiscGeneral; class MiscMovement;
}
namespace aw::csgo::mod {
class CommonUI : public Module<CommonUI> {};
extern aw::ui::Context* g_ui;
extern std::unique_ptr<ui::MainWindow> g_menuMainWindow;
extern std::unique_ptr<ui::SpectatorWindow> g_menuSpectatorWindow;
extern std::unique_ptr<ui::RadarWindow> g_menuRadarWindow;
extern ui::Radar* g_menuRadar;
extern std::unique_ptr<ui::PlayerListWindow> g_menuPlayerList;
extern std::unique_ptr<aw::ui::Console> g_menuConsole;
extern std::unique_ptr<aw::ui::ActiveBindsWindow> g_menuBinds;
extern ui::LegitbotTab* g_menuLegitbot;
extern ui::LegitAimbotTab* g_menuLegitAimbot;
extern ui::LegitOtherTab* g_menuLegitOther;
extern ui::LegitSemirageTab* g_menuLegitSemirage;
extern ui::LegitTriggerbotTab* g_menuLegitTriggerbot;
extern ui::LegitWeaponTab* g_menuLegitWeapon;
extern ui::RagebotTab* g_menuRagebot;
extern ui::RageAccuracyTab* g_menuRageAccuracy;
extern ui::RageAimbotTab* g_menuRageAimbot;
extern ui::RageAntiAimTab* g_menuRageAntiAim;
extern ui::RageHitscanTab* g_menuRageHitscan;
extern ui::VisualsTab* g_menuVisuals;
extern ui::VisualsChams* g_menuVisualsChams;
extern ui::VisualsOther* g_menuVisualsOther;
extern ui::VisualsSkins* g_menuVisualsSkins;
extern ui::VisualsWorld* g_menuVisualsWorld;
extern ui::VisualsEspBuilder* g_menuVisualsEsp;
extern ui::MiscTab* g_menuMisc;
extern ui::MiscEnhancement* g_menuMiscEnhancement;
extern ui::MiscGeneral* g_menuMiscGeneral;
extern ui::MiscMovement* g_menuMiscMovement;

namespace impl {
class CommonUI : public mod::CommonUI {
public:
    CommonUI();
protected:
    void OnInit(CommonInit&);
    void OnShutdown(CommonShutdown&);
    void OnFrame(gfx::RenderFrame&);
    void OnGameEvent(hk::GameEvent&);
private:
    int field8;
    bool previousLegit = false, previousRage = false, previousRadar = false;
};
}
}
namespace aw {
template<> csgo::mod::CommonUI* ModuleWithFactory<csgo::mod::CommonUI>::CreateModule();
}
