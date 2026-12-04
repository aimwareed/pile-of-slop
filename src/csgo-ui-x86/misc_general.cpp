#include "menu_pages.hpp"
#include "menu_controls.hpp"
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../csgo-sdk-x86/convar.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"

namespace aw::csgo::sdk { void UnlockConVars(); }

namespace aw::csgo::ui {
using namespace detail;
using aw::ui::Checkbox;
MiscGeneral::MiscGeneral(aw::ui::ObjectBase* parent) : Tab(parent) {
    SetName("General");
    restrictions = makeGroup(this, {328, 16, 296, 248}, "Restrictions");
    antiUntrusted = makeControl<Checkbox>(restrictions.get(), "Anti-Untrusted", "antiuntrusted",
                                          "Restrict various features on Valve servers.");
    setChecked(*antiUntrusted, true);
    antiSmac = makeControl<Checkbox>(restrictions.get(), "Anti-SMAC", "antismac",
                                     "Bypass various detections on Community servers.");
    setChecked(*antiSmac, true);

    bypass = makeGroup(this, {328, automatic, 296, 360}, "Bypass");
    bypassPure = makeControl<Checkbox>(bypass.get(), "Bypass sv_pure", "bypasspure",
                                       "Allow custom models and materials from csgo directory.");
    bypassCheats = makeControl<Checkbox>(bypass.get(), "Bypass sv_cheats", "bypasscheats", "Bypass protected convars.");
    disableCensorship = makeControl<Checkbox>(bypass.get(), "Disable Censorship", "disablecensorship",
                                              "Prevent banned words from being censored on chat.");
    auto button = [&](const char* name, void (*callback)(void*)) {
        auto control = std::make_unique<aw::ui::Button>(bypass.get());
        control->SetName(name);
        control->SetRect(0, automatic, 264, 32);
        control->SetCallback(callback, nullptr);
        return control;
    };
    achievements = button("Unlock Steam Achievements", AchievementCallback);
    hiddenConVars = button("Show Hidden ConVars", HiddenConVarsCallback);

    extra = makeGroup(this, {16, 16, 296, 360}, "Extra");
    playerList = makeControl<Checkbox>(extra.get(), "Player List", "playerlist", "Configure per player settings.");
    showSpectators = makeControl<Checkbox>(extra.get(), "Show Spectators", "showspec", "See who is spectating you.");
    showRanks = makeControl<Checkbox>(extra.get(), "Show Ranks", "rankreveal", "Show rank of players.");
    autoAccept = makeControl<Checkbox>(extra.get(), "Auto-Accept Match", "autoaccept", "Automatically accept matchmaking.");
    revealPlayers = makeControl<Checkbox>(extra.get(), "Overwatch Revealer", "owreveal",
                                         "Show player information in Overwatch demo.");

    logs = makeGroup(this, {16, automatic, 296, 248}, "Logs", "log");
    logShots = makeControl<aw::ui::Multibox>(logs.get(), "Log Shots", "shots", "Print information about shots fired.");
    localHits = makeControl<Checkbox>(logShots.get(), "Local Hits", "localhits");
    localMisses = makeControl<Checkbox>(logShots.get(), "Local Misses", "localmiss");
    friendlyShots = makeControl<Checkbox>(logShots.get(), "Friendly Shots", "friendlyhits");
    enemyShots = makeControl<Checkbox>(logShots.get(), "Enemy Shots", "enemyhits");
    purchases = makeControl<Checkbox>(logs.get(), "Log Purchases", "purchases", "Log purchases made by enemy team.");
    logConsole = makeControl<Checkbox>(logs.get(), "Log Console", "console", "Log console messages on screen.");
}
MiscGeneral::~MiscGeneral() = default;

void MiscGeneral::AchievementCallback(void*) {
    auto* engine = sdk::EngineClient::Get();
    auto* manager = engine->vtable->getAchievementMgr(engine);
    if (!manager) return;

    auto* gameType = sdk::GetConVar(0x67cb3b05); // game_type
    const int savedType = gameType->SilentGetInt();
    gameType->SilentSetInt(1);
    constexpr int playerSlot = 0;
    for (int i = 0; i < manager->vtable->getCount(manager, playerSlot); ++i) {
        auto* achievement = manager->vtable->getByIndex(manager, i, playerSlot);
        if (achievement && !achievement->vtable->isAchieved(achievement))
            manager->vtable->award(manager, achievement->vtable->getID(achievement), playerSlot);
    }
    gameType->SilentSetInt(savedType);
}

void MiscGeneral::HiddenConVarsCallback(void*) {
    sdk::UnlockConVars();
}
}
