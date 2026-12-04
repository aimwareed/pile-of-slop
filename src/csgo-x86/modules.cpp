#include "appearance.hpp"
#include "autostrafer.hpp"
#include "autothrow.hpp"
#include "camera.hpp"
#include "cheatsecurity.hpp"
#include "clientservernetinfo.hpp"
#include "crosshair.hpp"
#include "customgamestate.hpp"
#include "damageindicator.hpp"
#include "effectremoval.hpp"
#include "esp_drawhelper.hpp"
#include "esp_extender.hpp"
#include "esp_inferno.hpp"
#include "esp_overlay.hpp"
#include "esp_sound.hpp"
#include "eventlog.hpp"
#include "fakelag.hpp"
#include "fakelatency.hpp"
#include "gamematerials.hpp"
#include "gamescene_renderer.hpp"
#include "gamevisuals.hpp"
#include "hitmarker.hpp"
#include "legit_aimbot.hpp"
#include "localmovement.hpp"
#include "localplayer.hpp"
#include "localweapon.hpp"
#include "mapentitybreakables.hpp"
#include "modelchams.hpp"
#include "networksharedinfo.hpp"
#include "overwatchrevealer.hpp"
#include "predictionstate.hpp"
#include "preservekillfeed.hpp"
#include "rage_aimbot.hpp"
#include "rage_antiaim.hpp"
#include "replicated_gamestate.hpp"
#include "serverstate.hpp"
#include "shotlog.hpp"
#include "skinchanger.hpp"
#include "tracerbullet.hpp"
#include "tracergrenade.hpp"
#include "wallbanginfo.hpp"
#include "weaponiconatlas.hpp"

namespace aw::csgo::mod {
CheatSecurity* g_cheatSecurity;
LocalPlayer* g_localPlayer;
FakeLatency* g_fakelatency;
EspDrawHelper* g_espDrawHelper;
EspSound* g_espSound;
EspInferno* g_espInferno;
EspBulletTracer* g_espBulletTracer;
EspDamageIndicator* g_espDamage;
EspWallbang* g_espWallbang;
EspGrenadeOverlay* g_espGrenade;
Hitmarker* g_hitmarker;
WeaponIconAtlas* g_weaponIconAtlas;
class Spectator;
Spectator* g_spectator;

void RegisterModules(ModuleMgr* manager) {
    g_cheatSecurity = manager->RegisterModule<CheatSecurity>();
    g_localPlayer = manager->RegisterModule<LocalPlayer>();
    g_localWeapon = manager->RegisterModule<LocalWeapon>();
    g_localMovement = manager->RegisterModule<LocalMovement>();
    g_replicatedState = manager->RegisterModule<ReplicatedGameState>();
    g_mapEntityBreakables = manager->RegisterModule<MapEntityBreakables>();
    g_shotAnalysis = manager->RegisterModule<ShotAnalysis>();
    g_networkInfo = manager->RegisterModule<ClientServerNetInfo>();
    g_predictionState = manager->RegisterModule<PredictionState>();
    g_serverState = manager->RegisterModule<ServerState>();
    g_fakelag = manager->RegisterModule<FakeLag>();
    g_fakelatency = manager->RegisterModule<FakeLatency>();
    g_ragebot = manager->RegisterModule<RageAimbot>();
    g_antiaim = manager->RegisterModule<RageAntiAim>();
    g_legitbot = manager->RegisterModule<LegitAimbot>();
    g_entityExtender = manager->RegisterModule<EntityExtender>();
    g_espDrawHelper = manager->RegisterModule<EspDrawHelper>();
    g_espOverlay = manager->RegisterModule<EspOverlay>();
    g_espSound = manager->RegisterModule<EspSound>();
    g_modelChams = manager->RegisterModule<ModelChams>();
    g_espInferno = manager->RegisterModule<EspInferno>();
    g_espBulletTracer = manager->RegisterModule<EspBulletTracer>();
    g_espDamage = manager->RegisterModule<EspDamageIndicator>();
    g_espWallbang = manager->RegisterModule<EspWallbang>();
    g_espGrenade = manager->RegisterModule<EspGrenadeOverlay>();
    g_hitmarker = manager->RegisterModule<Hitmarker>();
    g_weaponIconAtlas = manager->RegisterModule<WeaponIconAtlas>();
    g_eventLogs = manager->RegisterModule<EventLog>();
    g_skinChanger = manager->RegisterModule<SkinChanger>();
    g_skinChangerPlayer = manager->RegisterModule<skinchanger::PlayerOverride>();
    g_skinChangerWeapon = manager->RegisterModule<skinchanger::WeaponOverride>();
    g_skinChangerWearable = manager->RegisterModule<skinchanger::WearableOverride>();
    g_gameSceneRenderer = manager->RegisterModule<GameSceneRenderer>();
    manager->RegisterModule<NetworkSharedInfo>();
    manager->RegisterModule<PreserveKillfeed>();
    manager->RegisterModule<GameMaterials>();
    manager->RegisterModule<Camera>();
    manager->RegisterModule<AutoStrafer>();
    manager->RegisterModule<Appearance>();
    manager->RegisterModule<CustomGameState>();
    manager->RegisterModule<GameVisuals>();
    manager->RegisterModule<Crosshair>();
    manager->RegisterModule<AutoThrow>();
    manager->RegisterModule<OverwatchRevealer>();
    manager->RegisterModule<EffectRemoval>();
}
}
