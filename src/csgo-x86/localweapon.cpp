#include "localweapon.hpp"
#include "predictionstate.hpp"
#include "replicated_record.hpp"
#include "../csgo-hk-x86/weapon_events.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/engineclient.hpp"
#include "../csgo-sdk-x86/gamerules.hpp"
#include "../csgo-sdk-x86/globalvars.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"
#include <climits>

namespace aw {
template<> csgo::mod::LocalWeapon* ModuleWithFactory<csgo::mod::LocalWeapon>::CreateModule() {
    return new csgo::mod::impl::LocalWeapon();
}
}
namespace aw::csgo::mod { LocalWeapon* g_localWeapon; }

namespace aw::csgo::mod::impl {
namespace {
sdk::BaseEntity* activeWeapon(sdk::CSPlayer* player) {
    return player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
}
}
LocalWeapon::LocalWeapon() {
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RegisterCallback(this, INT_MIN, CallbackFlags::Default, &LocalWeapon::OnPreMove);
    system->RegisterCallback(this, INT_MAX, CallbackFlags::Default, &LocalWeapon::OnFinishMove);
    system->RegisterCallback(this, -1, CallbackFlags::Default, &LocalWeapon::OnPreRunCommand);
    system->RegisterCallback(this, 1, CallbackFlags::Default, &LocalWeapon::OnPostRunCommand);
}
EulerAngles& LocalWeapon::GetViewAnglesLock() { return lockedAngles; }
bool LocalWeapon::IsViewAnglesLocked() { return anglesLocked; }
void LocalWeapon::OnPreMove(LocalPreMove&) {
    if (!g_serverState->GetCommandMask().count) anglesLocked = false;
}
void LocalWeapon::OnFinishMove(LocalFinishMove& move) {
    if (move.isFiring) {
        anglesLocked = true;
        lockedAngles = move.command->viewAngles;
    }
    attackReleased = !(move.command->buttons & 1) || !move.canAttack;
}
void LocalWeapon::OnPreRunCommand(hk::RunCommand&) {
    if (g_predictionState->IsPredicting()) return;
    if (auto* player = sdk::GetLocalPlayer())
        if (auto* weapon = activeWeapon(player))
            previousActivity = reinterpret_cast<sdk::BaseCombatWeapon*>(weapon)->GetActivity();
}
void LocalWeapon::OnPostRunCommand(hk::RunCommand& event) {
    if (g_predictionState->IsPredicting()) return;
    auto* player = sdk::GetLocalPlayer();
    if (!player) return;
    auto* weapon = activeWeapon(player);
    if (!weapon || weapon->Property<unsigned short>(sdk::EconEntity::__prop_GetItemDefinitionIndex) != 64) return;
    const int activity = reinterpret_cast<sdk::BaseCombatWeapon*>(weapon)->GetActivity();
    if (activity != previousActivity && activity == 208) {
        readyCommand = event.command->commandNumber + 3;
        activityStart = sdk::GlobalVars::Client().curtime;
    }
    if (event.command->commandNumber == readyCommand)
        weapon->Property<float>(sdk::WeaponCSBase::__prop_GetPostponeFireReadyTime) = activityStart + 0.23348f;
}
void LocalWeapon::UpdateWeaponFireVars(LocalPostMove& move, float time, bool checkAngleLock) {
    using namespace sdk;
    move.nextAttackTime = move.player->Property<float>(BaseCombatCharacter::__prop_GetNextAttack);
    move.canAttack = move.primaryReady = move.secondaryReady = move.fired = false;
    if (checkAngleLock && anglesLocked) return;
    auto* rules = CSGameRules::Get();
    if ((rules && rules->IsFreezePeriod()) || !(move.nextAttackTime <= time)) return;
    auto* entity = activeWeapon(move.player);
    if (!entity) return;
    if (entity->IsBaseClass(BaseCSGrenade::__table_DT_BaseCSGrenade, true)) {
        const float throwTime = entity->Property<float>(BaseCSGrenade::__prop_GetThrowTime);
        if (throwTime > 0) {
            move.fired = time >= throwTime;
            move.nextAttackTime = throwTime;
        }
        return;
    }
    const int clip = entity->Property<int>(BaseCombatWeapon::__prop_GetClip1);
    if (clip != -1 && clip <= 0) return;
    move.canAttack = true;
    move.nextAttackTime = entity->Property<float>(BaseCombatWeapon::__prop_GetNextPrimaryAttack);
    auto* weapon = reinterpret_cast<WeaponCSBase*>(entity);
    const bool revolver = weapon->GetItemDefinitionIndex() == 64;
    if (!weapon->GetCSWpnData()->fullAuto && !revolver && !attackReleased) return;
    move.primaryReady = time >= move.nextAttackTime;
    move.secondaryReady = time >= entity->Property<float>(BaseCombatWeapon::__prop_GetNextSecondaryAttack);
    if (entity->IsA<WeaponCSBaseGun>(true) && entity->Property<int>(WeaponCSBaseGun::__prop_GetBurstShotsRemaining) > 0) {
        move.nextAttackTime = entity->Property<float>(WeaponCSBaseGun::__prop_GetNextBurstShot);
        move.fired = time >= move.nextAttackTime;
    }
    if (revolver) {
        const int activity = reinterpret_cast<BaseCombatWeapon*>(entity)->GetActivity();
        if (activity == 208) move.nextAttackTime = entity->Property<float>(WeaponCSBase::__prop_GetPostponeFireReadyTime);
        if (activity != 208 || move.nextAttackTime >= time) move.primaryReady = move.secondaryReady = false;
    }
}
}
