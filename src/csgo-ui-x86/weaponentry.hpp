#pragma once
#include "../aw-ui-x86/object.hpp"

namespace aw::csgo::ui {
// Category names are recovered from the two menu string tables.
enum WeaponType : int {
    Shared, Zeus, Pistol, HeavyPistol, SubmachineGun, Rifle, Shotgun, Scout,
    AutoSniper, Sniper, LightMachineGun, Knife
};
class WeaponEntry : public aw::ui::Object<WeaponEntry> {
public:
    static constexpr unsigned int typeId = 2097075238;
    explicit WeaponEntry(aw::ui::ObjectBase* parent);
    bool AllowVarHelper() override;
    WeaponType category; // Assigned by WeaponGroupbox::GetChildren.
};
} // namespace aw::csgo::ui
