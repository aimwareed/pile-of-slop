#pragma once
#include "../aw-ui-x86/tab.hpp"
#include "../aw-gfx-x86/texture.hpp"
#include "skin_items.hpp"
#include <cstddef>
#include <memory>
#include <vector>

namespace aw::ui { class Groupbox; class Checkbox; class Slider; class Keybox; class Combobox; class Radio; class Multibox; class ColorPicker; }

namespace aw::ui { class Button; class Editbox; class Listbox; }
namespace aw::csgo::hk::impl { class D3D9Device; }
namespace aw::csgo::mod { class GameSceneEconEntity; namespace impl { class SkinChanger; class CommonUI; class EventLog; class EspDamageIndicator; class Hitmarker; } }
namespace aw::csgo::sdk { class CSPlayer; struct StudioHitbox; struct StudioHitboxSet; }
namespace aw::csgo::mod::impl { class LegitAimbot; class RageAimbot; class Crosshair; class PreserveKillfeed; class ReplicatedGameState; class GameMaterials; class Camera; class EspSound; class EspInferno; }
namespace aw::csgo::mod::impl { class EffectRemoval; class GameVisuals; class ModelChams; }
namespace aw::csgo::mod::impl { class NetworkSharedInfo; class Appearance; class ServerState; class FakeLag; class FakeLatency; }
namespace aw::csgo::mod::impl { class RageAntiAim; }
namespace aw::csgo::mod::impl { class CustomGameState; class CheatSecurity; class OverwatchRevealer; }
namespace aw::csgo::mod::impl { class AutoStrafer; class AutoThrow; class LocalMovement; class ShotAnalysis; }
namespace aw::csgo::mod { class ReplicatedPlayer; class ReplicatedLocalPlayer; class ReplicatedEnemyPlayer; }
namespace aw::csgo::mod { class EspGrenadeTrace; namespace impl { class EspGrenadeOverlay; } }
namespace aw::csgo::mod::impl { class EspDrawHelper; class EspOverlay; class EspBulletTracer; class EspWallbang; }
namespace aw::gfx { class Texture; template<class> class ResourceRef; }
namespace aw::csgo::mod { class GameScene; class GameSceneEntity; class EspEntityBase; class EspEntityEnemy; class EspEntityFriend; class EspEntityWeapon; }
namespace aw::csgo::ui {
class EspSceneView;
class GameSceneView;
class VisualsChamsEntity;
class VisualsChamsBuilder;
class StickerSelect;
class WeaponGroupbox;
class HitboxSelection;
class AntiAimSelection;
enum WeaponType : int;

// Navigation constructors supply each allocation size. Unrecovered page fields
// follow the 224-byte MSVC Tab base. Each page owns its destructor.
class LegitAimbotTab : public aw::ui::Tab {
    friend class mod::impl::LegitAimbot;
public:
    explicit LegitAimbotTab(aw::ui::ObjectBase* parent);
    ~LegitAimbotTab() override;
    void UpdateWeapon(WeaponType weapon);
    int GetHitboxOrderPriority(sdk::StudioHitbox* box, int index);
private:
    std::unique_ptr<aw::ui::Groupbox> toggle;
    std::unique_ptr<aw::ui::Checkbox> enabled;
    std::unique_ptr<aw::ui::Keybox> aimKey, toggleKey;
    std::unique_ptr<aw::ui::Groupbox> weaponSettings;
    std::unique_ptr<aw::ui::Checkbox> autoFire, fireOnPress;
    std::unique_ptr<aw::ui::Slider> pistolInterval;
    std::unique_ptr<WeaponGroupbox> hitboxGroup;
    std::vector<std::unique_ptr<HitboxSelection>> hitboxes;
    std::vector<std::unique_ptr<aw::ui::Slider>> advance;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> nearest;
};

class LegitTriggerbotTab : public aw::ui::Tab {
    friend class mod::impl::LegitAimbot;
public:
    explicit LegitTriggerbotTab(aw::ui::ObjectBase* parent);
    ~LegitTriggerbotTab() override;
    void UpdateWeapon(WeaponType weapon);
    void GetScanHitboxes(sdk::StudioHitboxSet* set, int* indices, int* count);
private:
    std::unique_ptr<WeaponGroupbox> hitboxGroup;
    std::vector<std::unique_ptr<HitboxSelection>> hitboxes;
    std::unique_ptr<aw::ui::Groupbox> toggle;
    std::unique_ptr<aw::ui::Checkbox> enabled;
    std::unique_ptr<aw::ui::Keybox> triggerKey;
    std::unique_ptr<aw::ui::Checkbox> autoFire;
    std::unique_ptr<WeaponGroupbox> weaponSettings;
    std::vector<std::unique_ptr<aw::ui::Slider>> delay, burst, hitChance;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> antiRecoil;
};

class LegitWeaponTab : public aw::ui::Tab {
    friend class mod::impl::LegitAimbot;
public:
    explicit LegitWeaponTab(aw::ui::ObjectBase* parent);
    ~LegitWeaponTab() override;
    float GetMaxFOV();
    void UpdateWeapon(WeaponType weapon);
private:
    std::unique_ptr<WeaponGroupbox> aiming, accuracy, target, visibility;
    std::vector<std::unique_ptr<aw::ui::Slider>> smooth;
    std::vector<std::unique_ptr<aw::ui::Radio>> smoothType;
    std::vector<std::unique_ptr<aw::ui::Slider>> randomize, curve;
    std::vector<std::unique_ptr<aw::ui::Combobox>> recoil;
    std::vector<std::unique_ptr<aw::ui::Slider>> horizontal, vertical;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> nonSticky;
    std::vector<std::unique_ptr<aw::ui::Slider>> switchDelay, minimumFov, maximumFov, firstShotDelay;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> autoWall, throughSmoke;
};

class LegitOtherTab : public aw::ui::Tab {
    friend class mod::impl::LegitAimbot;
public:
    explicit LegitOtherTab(aw::ui::ObjectBase* parent);
    ~LegitOtherTab() override;
private:
    std::unique_ptr<aw::ui::Groupbox> movement;
    std::unique_ptr<aw::ui::Checkbox> walkCustom;
    std::unique_ptr<aw::ui::Slider> walkSpeed;
    std::unique_ptr<aw::ui::Checkbox> quickStop;
    std::unique_ptr<aw::ui::Groupbox> extra;
    std::unique_ptr<aw::ui::Slider> backtrack;
    std::unique_ptr<aw::ui::Checkbox> knifeTrigger;
};

class LegitSemirageTab : public aw::ui::Tab {
    friend class mod::impl::LegitAimbot;
    friend class mod::ReplicatedEnemyPlayer;
public:
    explicit LegitSemirageTab(aw::ui::ObjectBase* parent);
    ~LegitSemirageTab() override;
private:
    std::unique_ptr<aw::ui::Groupbox> aimbot;
    std::unique_ptr<aw::ui::Checkbox> silentAimbot, autoStop;
    std::unique_ptr<aw::ui::Groupbox> position;
    std::unique_ptr<aw::ui::Checkbox> backtracking, resolver;
    std::unique_ptr<aw::ui::Groupbox> antiAim;
    std::unique_ptr<aw::ui::Radio> type;
    std::unique_ptr<aw::ui::Keybox> offKey, leftKey, rightKey, autoKey;
    std::unique_ptr<aw::ui::Checkbox> enemy, onKnife, onGrenade;
};

class RageAimbotTab : public aw::ui::Tab {
    friend class mod::impl::RageAimbot;
    friend class mod::impl::EspOverlay;
    friend class mod::impl::Camera;
    friend class mod::ReplicatedEnemyPlayer;
    friend class mod::impl::ReplicatedGameState;
    friend class mod::ReplicatedPlayer;
    friend class mod::impl::Crosshair;
public:
    explicit RageAimbotTab(aw::ui::ObjectBase* parent);
    ~RageAimbotTab() override;
    float GetFOV();
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::unique_ptr<aw::ui::Groupbox> toggle;
    std::unique_ptr<aw::ui::Radio> enabled, knife;
    std::unique_ptr<aw::ui::Groupbox> position;
    std::unique_ptr<aw::ui::Combobox> resolver;
    std::unique_ptr<aw::ui::Multibox> backtracking;
    std::unique_ptr<aw::ui::Checkbox> backtrack, priority, futureAim;
    std::unique_ptr<aw::ui::Groupbox> target;
    std::unique_ptr<aw::ui::Combobox> selection;
    std::unique_ptr<aw::ui::Slider> fov;
    std::unique_ptr<aw::ui::Checkbox> lock;
    std::unique_ptr<aw::ui::Groupbox> aiming;
    std::unique_ptr<aw::ui::Checkbox> silentAim, antiRecoil;
};

class RageAccuracyTab : public aw::ui::Tab {
    friend class mod::impl::RageAimbot;
    friend class mod::impl::LocalMovement;
public:
    explicit RageAccuracyTab(aw::ui::ObjectBase* parent);
    ~RageAccuracyTab() override;
    bool IsAutoScope();
    void UpdateWeapon(WeaponType weapon);
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::unique_ptr<WeaponGroupbox> attack;
    std::vector<std::unique_ptr<aw::ui::Radio>> fireMode;
    std::unique_ptr<WeaponGroupbox> automate;
    std::vector<std::unique_ptr<aw::ui::Multibox>> autoFire;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> pistol, revolver;
    std::vector<std::unique_ptr<aw::ui::Multibox>> autoScope;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> scope, unscope, stop;
    std::vector<std::unique_ptr<aw::ui::Multibox>> autoStop;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> warp, early, slowWalk, duck, inMolotov, inAir, betweenShots;
    std::unique_ptr<aw::ui::Groupbox> walkbot;
    std::unique_ptr<aw::ui::Checkbox> peekEnabled;
    std::unique_ptr<aw::ui::Keybox> peekKey;
    std::unique_ptr<aw::ui::Checkbox> peekIndicator;
    std::unique_ptr<aw::ui::ColorPicker> peekColor2, peekColor1;
    std::unique_ptr<aw::ui::Combobox> peekType;
    std::unique_ptr<aw::ui::Checkbox> peekOrigin;
    std::unique_ptr<aw::ui::Groupbox> movement;
    std::unique_ptr<aw::ui::Keybox> slowKey;
    std::unique_ptr<aw::ui::Slider> slowSpeed;
    std::unique_ptr<aw::ui::Checkbox> quickStop;
};

class RageHitscanTab : public aw::ui::Tab {
    friend class mod::impl::RageAimbot;
public:
    explicit RageHitscanTab(aw::ui::ObjectBase* parent);
    ~RageHitscanTab() override;
    void UpdateWeapon(WeaponType weapon);
    bool IsBodyAimExposed(sdk::CSPlayer* player);
    bool IsBodyAimPriority(sdk::CSPlayer* player);
    bool IsForceHeadOverlap(sdk::CSPlayer* player);
    bool IsPreferHeadOverlap(sdk::CSPlayer* player);
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::unique_ptr<WeaponGroupbox> hitbox;
    std::vector<std::unique_ptr<aw::ui::Multibox>> head;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> headPriority, headExposed;
    std::vector<std::unique_ptr<aw::ui::Multibox>> body;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> bodyPriority, bodyLethal, bodyExposed;
    std::vector<std::unique_ptr<aw::ui::Multibox>> limbs;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> limbsExposed;
    std::unique_ptr<WeaponGroupbox> accuracy;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> autoWall;
    std::vector<std::unique_ptr<aw::ui::Slider>> minDamage, minDamageTolerance, hitChance, burstChance;
    std::unique_ptr<WeaponGroupbox> extra;
    std::vector<std::unique_ptr<aw::ui::Multibox>> safePoint;
    std::vector<std::unique_ptr<aw::ui::Checkbox>> preferHead, preferBody, preferLimbs, forceHead, forceBody, forceLimbs, safePrediction;
};

class RageAntiAimTab : public aw::ui::Tab {
public:
    explicit RageAntiAimTab(aw::ui::ObjectBase* parent);
    ~RageAntiAimTab() override;
    float GetPitch(float pitch);
    float GetRoll();
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    friend class mod::impl::RageAntiAim;
    std::unique_ptr<aw::ui::Groupbox> baseGroup;
    std::unique_ptr<AntiAimSelection> base;
    std::unique_ptr<aw::ui::Groupbox> leftGroup;
    std::unique_ptr<AntiAimSelection> left;
    std::unique_ptr<aw::ui::Groupbox> rightGroup;
    std::unique_ptr<AntiAimSelection> right;
    std::unique_ptr<aw::ui::Groupbox> extra;
    std::unique_ptr<aw::ui::Keybox> fakeDuck;
    std::unique_ptr<aw::ui::Groupbox> condition;
    std::unique_ptr<aw::ui::Multibox> disable;
    std::unique_ptr<aw::ui::Checkbox> use, knife, grenade, freezeTime;
    std::unique_ptr<aw::ui::Groupbox> advanced;
    std::unique_ptr<aw::ui::Multibox> autoDirection;
    std::unique_ptr<aw::ui::Checkbox> atTargets, atEdges, roll;
    std::unique_ptr<aw::ui::Combobox> pitch;
    std::unique_ptr<aw::ui::Checkbox> antiResolver;
    std::unique_ptr<aw::ui::Keybox> exposeKey;
    std::unique_ptr<aw::ui::Combobox> exposeType;
    std::unique_ptr<aw::ui::ObjectBase> unusedControls[3];
};

class VisualsEspBuilder : public aw::ui::Tab {
public:
    explicit VisualsEspBuilder(aw::ui::ObjectBase* parent);
    ~VisualsEspBuilder() override;
    void Update(aw::ui::ObjectUpdate& update) override;
    EspSceneView* GetPreviewView() const { return view.get(); }
    mod::GameSceneEntity* GetWeaponModel() const { return droppedWeapon.get(); }
    mod::EspEntityEnemy* GetEntityEnemy();
    mod::EspEntityFriend* GetEntityFriendly();
    mod::EspEntityWeapon* GetEntityWeapon();
    mod::EspEntityBase* GetSelectedEntity();
private:
    std::unique_ptr<aw::ui::Groupbox> preview;
    std::unique_ptr<aw::ui::ObjectBase> control228;
    std::unique_ptr<mod::GameSceneEntity> terrorist, counterTerrorist, droppedWeapon;
    std::unique_ptr<mod::EspEntityEnemy> enemy;
    std::unique_ptr<mod::EspEntityFriend> friendly;
    std::unique_ptr<mod::EspEntityWeapon> weapon;
    std::unique_ptr<EspSceneView> view;
    std::unique_ptr<mod::GameScene> scene;
    std::unique_ptr<aw::ui::ObjectBase> control264, control268;
    gfx::ResourceRef<gfx::Texture> texture;
    std::unique_ptr<aw::ui::Combobox> selection;
    int previousSelection = -1;
};

class VisualsChams : public aw::ui::Tab {
    friend class mod::impl::RageAimbot;
    friend class mod::impl::ModelChams;
    friend class mod::ReplicatedEnemyPlayer;
    friend class mod::impl::ReplicatedGameState;
public:
    explicit VisualsChams(aw::ui::ObjectBase* parent);
    ~VisualsChams() override;
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    friend class VisualsChamsEntity;
    void BuildScene();
    std::unique_ptr<aw::ui::Groupbox> filter;
    std::unique_ptr<aw::ui::Listbox> selection;
    std::unique_ptr<aw::ui::Groupbox> preview;
    std::unique_ptr<GameSceneView> view;
    std::unique_ptr<mod::GameScene> scene;
    std::unique_ptr<VisualsChamsEntity> player, droppedWeapon, grenade, rock, viewModel;
    gfx::ResourceRef<gfx::Texture> texture;
    std::unique_ptr<VisualsChamsBuilder> friendly, friendlyAttachments, friendlyRagdoll;
    std::unique_ptr<VisualsChamsBuilder> enemy, enemyAttachments, enemyRagdoll;
    std::unique_ptr<VisualsChamsBuilder> local, localWeapon, localArms, localAttachments, ghost;
    std::unique_ptr<VisualsChamsBuilder> backtrack, onShot, weapon, nades;
    int previousSelection = -1, selected = 0;
    std::vector<VisualsChamsBuilder*> builders;
};

class VisualsWorld : public aw::ui::Tab {
    friend class mod::impl::EffectRemoval;
    friend class mod::impl::EspWallbang;
    friend class mod::impl::EspBulletTracer;
    friend class mod::impl::EspOverlay;
    friend class mod::EspGrenadeTrace;
    friend class mod::impl::EspGrenadeOverlay;
    friend class mod::impl::Camera;
    friend class mod::impl::GameMaterials;
    friend class mod::impl::GameVisuals;
    friend class mod::impl::EspSound;
    friend class mod::impl::EspInferno;
    friend class mod::impl::ReplicatedGameState;
    friend class mod::ReplicatedLocalPlayer;
public:
    explicit VisualsWorld(aw::ui::ObjectBase* parent);
    ~VisualsWorld() override;
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    friend class mod::impl::EspDamageIndicator;
    friend class mod::impl::Hitmarker;
    std::unique_ptr<aw::ui::Groupbox> camera;
    std::unique_ptr<aw::ui::Checkbox> thirdPerson;
    std::unique_ptr<aw::ui::Slider> distance, fov, viewmodelFov;
    std::unique_ptr<aw::ui::Checkbox> smoothGhost;
    std::unique_ptr<aw::ui::Groupbox> helper;
    std::unique_ptr<aw::ui::Multibox> wallbang;
    std::unique_ptr<aw::ui::Checkbox> wallDamage, wallCircle, wallCrosshair;
    std::unique_ptr<aw::ui::Combobox> outOfView;
    std::unique_ptr<aw::ui::Slider> outOfViewScale;
    std::unique_ptr<aw::ui::Multibox> inferno;
    std::unique_ptr<aw::ui::Checkbox> fireLocal, fireFriendly, fireEnemy;
    std::unique_ptr<aw::ui::Multibox> grenadeTracer;
    std::unique_ptr<aw::ui::Checkbox> tracerLocal;
    std::unique_ptr<aw::ui::ColorPicker> tracerLocalColor;
    std::unique_ptr<aw::ui::Checkbox> tracerFriendly;
    std::unique_ptr<aw::ui::ColorPicker> tracerFriendlyColor;
    std::unique_ptr<aw::ui::Checkbox> tracerEnemy;
    std::unique_ptr<aw::ui::ColorPicker> tracerEnemyColor;
    std::unique_ptr<aw::ui::Multibox> grenadeWarning;
    std::unique_ptr<aw::ui::Checkbox> warnLocal, warnFriendly, warnEnemy, damageIndicator;
    std::unique_ptr<aw::ui::Combobox> bulletMode;
    std::unique_ptr<aw::ui::Multibox> bulletFilter;
    std::unique_ptr<aw::ui::Checkbox> bulletLocal;
    std::unique_ptr<aw::ui::ColorPicker> bulletLocalColor;
    std::unique_ptr<aw::ui::Checkbox> bulletFriendly;
    std::unique_ptr<aw::ui::ColorPicker> bulletFriendlyColor;
    std::unique_ptr<aw::ui::Checkbox> bulletEnemy;
    std::unique_ptr<aw::ui::ColorPicker> bulletEnemyColor;
    std::unique_ptr<aw::ui::Multibox> hitEffects;
    std::unique_ptr<aw::ui::Checkbox> hitSound, hitMarker;
    std::unique_ptr<aw::ui::ObjectBase> field384;
    std::unique_ptr<aw::ui::Checkbox> sounds;
    std::unique_ptr<aw::ui::Groupbox> materials;
    std::unique_ptr<aw::ui::Checkbox> walls;
    std::unique_ptr<aw::ui::ColorPicker> wallsColor;
    std::unique_ptr<aw::ui::Checkbox> staticProps;
    std::unique_ptr<aw::ui::ColorPicker> propsColor;
    std::unique_ptr<aw::ui::Combobox> skybox;
    std::unique_ptr<aw::ui::ColorPicker> skyColor;
};

class VisualsSkins : public aw::ui::Tab {
public:
    explicit VisualsSkins(aw::ui::ObjectBase* parent);
    ~VisualsSkins() override;
    void InitializeSkins();
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    friend class mod::impl::SkinChanger;
    void AddSkinButton();
    void RemoveSkinButton();
    void OnItemSelect();
    static bool OnListSelect(aw::ui::Listbox* list, unsigned index);

    std::unique_ptr<aw::ui::Checkbox> enabled;
    std::unique_ptr<aw::ui::Groupbox> preview;
    std::unique_ptr<GameSceneView> view;
    std::unique_ptr<mod::GameScene> scene;
    std::unique_ptr<mod::GameSceneEconEntity> model;
    std::unique_ptr<aw::ui::Groupbox> listGroup;
    std::unique_ptr<aw::ui::Listbox> list;
    std::unique_ptr<aw::ui::Button> add, remove;
    std::unique_ptr<aw::ui::Groupbox> configuration;
    std::unique_ptr<aw::ui::Combobox> item, paintKit;
    std::unique_ptr<aw::ui::Slider> wear;
    std::unique_ptr<aw::ui::Editbox> seed, statTrak, customName;
    std::unique_ptr<aw::ui::Groupbox> stickerGroup;
    std::unique_ptr<StickerSelect> stickers[5];
    std::vector<SkinChangerItem> items;
    std::vector<SkinSavedItem> saved;
};

class VisualsOther : public aw::ui::Tab {
    friend class hk::impl::D3D9Device;
    friend class mod::impl::GameVisuals;
    friend class mod::impl::ModelChams;
    friend class mod::impl::NetworkSharedInfo;
    friend class mod::impl::EffectRemoval;
    friend class mod::impl::EspWallbang;
    friend class mod::impl::EspDrawHelper;
    friend class mod::impl::EspOverlay;
    friend class mod::impl::Crosshair;
    friend class mod::impl::PreserveKillfeed;
    friend class Radar;
    friend class mod::impl::CommonUI;
public:
    explicit VisualsOther(aw::ui::ObjectBase* parent);
    ~VisualsOther() override;
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::unique_ptr<aw::ui::Groupbox> extra;
    std::unique_ptr<aw::ui::Checkbox> radar;
    std::unique_ptr<aw::ui::Slider> radarRange, radarAlpha;
    std::unique_ptr<aw::ui::Checkbox> crosshair;
    std::unique_ptr<aw::ui::ColorPicker> crosshairColor;
    std::unique_ptr<aw::ui::Combobox> recoilCrosshair;
    std::unique_ptr<aw::ui::ColorPicker> recoilColor;
    std::unique_ptr<aw::ui::Checkbox> antiObs, antiScreenshot, preserveKillfeed;
    std::unique_ptr<aw::ui::Groupbox> effects;
    std::unique_ptr<aw::ui::Multibox> removal;
    std::unique_ptr<aw::ui::Checkbox> noFlash, noSmoke, noRecoil, noScope, noScopeOverlay,
        noScopeDirt, noPostProcess, noSky, noFog;
    std::unique_ptr<aw::ui::Groupbox> performance;
    std::unique_ptr<aw::ui::Multibox> performanceOptions;
    std::unique_ptr<aw::ui::Checkbox> noTeammates, noEnemies, noWeapons, noRagdolls, disableFarModels;
    std::unique_ptr<aw::ui::Groupbox> other;
    std::unique_ptr<aw::ui::Combobox> sharedEsp;
};

class MiscGeneral : public aw::ui::Tab {
    friend class mod::impl::GameVisuals;
public:
    explicit MiscGeneral(aw::ui::ObjectBase* parent);
    ~MiscGeneral() override;
private:
    friend class mod::impl::CheatSecurity;
    friend class mod::impl::CustomGameState;
    friend class mod::impl::OverwatchRevealer;
    friend class mod::impl::EventLog;
    friend class mod::impl::ShotAnalysis;
    friend class mod::impl::CommonUI;
    static void AchievementCallback(void*);
    static void HiddenConVarsCallback(void*);
    std::unique_ptr<aw::ui::Groupbox> restrictions;
    std::unique_ptr<aw::ui::Checkbox> antiUntrusted, antiSmac;
    std::unique_ptr<aw::ui::Groupbox> extra;
    std::unique_ptr<aw::ui::Checkbox> playerList, showSpectators, showRanks, autoAccept, revealPlayers;
    std::unique_ptr<aw::ui::Groupbox> logs;
    std::unique_ptr<aw::ui::Multibox> logShots;
    std::unique_ptr<aw::ui::Checkbox> localHits, localMisses, friendlyShots, enemyShots, purchases, logConsole;
    std::unique_ptr<aw::ui::Groupbox> bypass;
    std::unique_ptr<aw::ui::Checkbox> bypassPure, bypassCheats, disableCensorship;
    std::unique_ptr<aw::ui::Button> achievements, hiddenConVars;
};

class MiscMovement : public aw::ui::Tab {
    friend class mod::impl::LocalMovement;
    friend class mod::impl::AutoStrafer;
    friend class mod::impl::AutoThrow;
public:
    explicit MiscMovement(aw::ui::ObjectBase* parent);
    ~MiscMovement() override;
private:
    std::unique_ptr<aw::ui::Groupbox> jump;
    std::unique_ptr<aw::ui::Combobox> autoJump;
    std::unique_ptr<aw::ui::Keybox> edgeJump;
    std::unique_ptr<aw::ui::Checkbox> duckJump;
    std::unique_ptr<aw::ui::Keybox> autoJumpBug;
    std::unique_ptr<aw::ui::Groupbox> other;
    std::unique_ptr<aw::ui::Checkbox> fastDuck, slideWalk;
    std::unique_ptr<aw::ui::Groupbox> autoThrow;
    std::unique_ptr<aw::ui::Checkbox> throwEnabled;
    std::unique_ptr<aw::ui::Slider> grenadeDistance, incendiaryDistance;
    std::unique_ptr<aw::ui::Groupbox> strafe;
    std::unique_ptr<aw::ui::Checkbox> strafeEnabled, airStrafe;
    std::unique_ptr<aw::ui::Combobox> strafeMode;
    std::unique_ptr<aw::ui::Keybox> circleStrafe, snakeStrafe;
    std::unique_ptr<aw::ui::Slider> strafeLimit;
    std::unique_ptr<aw::ui::Checkbox> wasdStrafe, disableOnNade;
    std::unique_ptr<aw::ui::Groupbox> speedBurst;
    std::unique_ptr<aw::ui::Checkbox> burstEnabled;
    std::unique_ptr<aw::ui::Keybox> burstKey;
    std::unique_ptr<aw::ui::Checkbox> burstIndicator;
};

class MiscEnhancement : public aw::ui::Tab {
    friend class mod::impl::Appearance;
    friend class mod::impl::FakeLatency;
    friend class mod::impl::ReplicatedGameState;
    friend class mod::impl::ServerState;
    friend class mod::impl::FakeLag;
public:
    explicit MiscEnhancement(aw::ui::ObjectBase* parent);
    ~MiscEnhancement() override;
    void Update(aw::ui::ObjectUpdate& update) override;
private:
    std::unique_ptr<aw::ui::Groupbox> lag;
    std::unique_ptr<aw::ui::Checkbox> lagEnabled, peek;
    std::unique_ptr<aw::ui::Keybox> lagKey;
    std::unique_ptr<aw::ui::Combobox> pattern;
    std::unique_ptr<aw::ui::Slider> factor;
    std::unique_ptr<aw::ui::Multibox> conditions;
    std::unique_ptr<aw::ui::Checkbox> standing, inAir, moving;
    std::unique_ptr<aw::ui::Groupbox> latency;
    std::unique_ptr<aw::ui::Checkbox> latencyEnabled;
    std::unique_ptr<aw::ui::Keybox> latencyKey;
    std::unique_ptr<aw::ui::Slider> latencyAmount;
    std::unique_ptr<aw::ui::Groupbox> appearance;
    std::unique_ptr<aw::ui::Keybox> stealName;
    std::unique_ptr<aw::ui::Checkbox> invisibleName, chatSpam, clanTag;
    std::unique_ptr<aw::ui::Groupbox> server;
    std::unique_ptr<aw::ui::Slider> maxUnlag, maxProcessTicks;
};
} // namespace aw::csgo::ui
