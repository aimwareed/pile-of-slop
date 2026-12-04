#include "weaponentry.hpp"

namespace aw::csgo::ui {
WeaponEntry::WeaponEntry(aw::ui::ObjectBase* parent) : Object(parent) {}
bool WeaponEntry::AllowVarHelper() { return false; }
} // namespace aw::csgo::ui
