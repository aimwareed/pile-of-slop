#include "esp_entity_base.hpp"
#include "../csgo-sdk-x86/baseplayer.hpp"
#include "../csgo-sdk-x86/grenade.hpp"
#include "../csgo-sdk-x86/plantedc4.hpp"
#include "../csgo-ui-x86/wnd_playerlist.hpp"

namespace aw::csgo::mod {
extern std::unique_ptr<ui::PlayerListWindow> g_menuPlayerList;

EspEntityBase::EspEntityBase(aw::ui::ObjectBase* parent) : Groupbox(parent) {
    SetName("Options");
    SetRect(328, 16, 296, 300);
}
EspEntityBase::~EspEntityBase() = default;
bool EspEntityBase::AllowVarHelper() { return false; }
bool EspEntityBase::IsPlayer() { return false; }
bool EspEntityBase::IsWeapon() { return false; }
bool EspEntityBase::IsEnemy() { return false; }
gfx::Color EspEntityBase::GetDefaultBoxColor() { return {255, 255, 255, 255}; }

void EspEntityBase::Build() {
    box = std::make_unique<EspElementBox>(this);
    box->SetColor(GetDefaultBoxColor());
    elements.push_back(box.get());
    if (IsPlayer()) {
        namePlayer = std::make_unique<EspElementNamePlayer>(this);
        ammo = std::make_unique<EspElementAmmo>(this);
        health = std::make_unique<EspElementHealth>(this);
        skeleton = std::make_unique<EspElementSkeleton>(this);
        armor = std::make_unique<EspElementArmor>(this);
        money = std::make_unique<EspElementMoney>(this);
        ping = std::make_unique<EspElementPing>(this);
        flags = std::make_unique<EspElementFlags>(this);
        weapon = std::make_unique<EspElementWeapon>(this);
        barrel = std::make_unique<EspElementBarrel>(this);
        dormant = std::make_unique<EspElementDormant>(this);
    }
    if (IsWeapon()) {
        nameWeapon = std::make_unique<EspElementNameWeapon>(this);
        nades = std::make_unique<EspElementNades>(this);
        ammo = std::make_unique<EspElementAmmo>(this);
        c4Timer = std::make_unique<EspElementC4Timer>(this);
        defuser = std::make_unique<EspElementDefuser>(this);
        dangerZone = std::make_unique<EspElementDangerZone>(this);
    }
    if (IsPlayer()) {
        elements.insert(elements.end(), {ammo.get(), health.get(), namePlayer.get(), skeleton.get(), armor.get(),
                                         money.get(), ping.get(), flags.get(), barrel.get(), weapon.get()});
    }
    if (IsWeapon())
        elements.insert(elements.end(), {ammo.get(), nameWeapon.get(), nades.get(), c4Timer.get(), defuser.get()});
    for (auto* element : elements) drawOrder.push_back(element);
}

gfx::Color EspEntityBase::GetBoxColor(sdk::BaseEntity* entity) {
    if (entity) {
        if (entity->IsBaseClass(sdk::PlantedC4::__table_DT_PlantedC4, false) ||
            entity->IsA<sdk::BaseCSGrenadeProjectile>(true)) return {255, 255, 255, 255};
        if (g_menuPlayerList->IsFriendHighlight(entity)) return g_menuPlayerList->GetFriendHighlightColor(entity);
    }
    return box->GetColor();
}

bool EspEntityPlayer::IsPlayer() { return true; }
bool EspEntityEnemy::IsEnemy() { return true; }
gfx::Color EspEntityEnemy::GetDefaultBoxColor() { return {240, 60, 30, 255}; }
bool EspEntityFriend::IsEnemy() { return false; }
gfx::Color EspEntityFriend::GetDefaultBoxColor() { return {30, 154, 247, 255}; }
bool EspEntityWeapon::IsWeapon() { return true; }
gfx::Color EspEntityWeapon::GetDefaultBoxColor() { return {200, 200, 100, 255}; }
void EspEntityWeapon::Build() {
    EspEntityBase::Build();
    box->mode->SetDefaultValue(0);
    box->precision->SetValue(true);
    box->precision->SetDefault();
    box->precision->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);
    box->precision->SetFlag(aw::ui::ObjectFlag::SkipConfig, true, false);
}
}
