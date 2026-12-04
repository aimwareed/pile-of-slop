#include "localmove.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/weapon_csbase.hpp"

namespace aw::csgo::mod {
LocalMovement* g_localMovement;
RageAntiAim* g_antiaim;

bool LocalMoveBase::IsInputMoving() { return (input->buttons & 0x618) != 0; }

bool LocalPostMove::IsFiring() {
    if (canAttack && primaryReady && (command->buttons & 1)) return true;
    auto* entity = player->Property<sdk::BaseHandle>(sdk::BaseCombatCharacter::__prop_GetActiveWeapon).Get();
    auto* weapon = reinterpret_cast<sdk::WeaponCSBase*>(entity);
    if (weapon && (weapon->IsKnife() || (weapon->GetItemDefinitionIndex() == 64 && !primaryReady)) &&
        canAttack && secondaryReady && (command->buttons & 0x800)) return true;
    return fired;
}
}
