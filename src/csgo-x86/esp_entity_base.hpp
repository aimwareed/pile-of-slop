#pragma once
#include "esp_elements.hpp"
#include "../aw-ui-x86/groupbox.hpp"

namespace aw::csgo::sdk { class BaseEntity; }
namespace aw::csgo::mod {
class EspEntityBase : public aw::ui::Groupbox {
public:
    explicit EspEntityBase(aw::ui::ObjectBase* parent);
    ~EspEntityBase() override;
    bool AllowVarHelper() override;
    virtual void Build();
    virtual bool IsPlayer();
    virtual bool IsWeapon();
    virtual bool IsEnemy();
    virtual gfx::Color GetDefaultBoxColor();
    gfx::Color GetBoxColor(sdk::BaseEntity* entity);

    std::vector<EspElementBase*> elements, drawOrder, elements184;
    std::unique_ptr<EspElementBox> box;
    std::unique_ptr<EspElementAmmo> ammo;
    std::unique_ptr<EspElementNamePlayer> namePlayer;
    std::unique_ptr<EspElementWeapon> weapon;
    std::unique_ptr<EspElementSkeleton> skeleton;
    std::unique_ptr<EspElementHealth> health;
    std::unique_ptr<EspElementArmor> armor;
    std::unique_ptr<EspElementMoney> money;
    std::unique_ptr<EspElementPing> ping;
    std::unique_ptr<EspElementFlags> flags;
    std::unique_ptr<EspElementBarrel> barrel;
    std::unique_ptr<EspElementDormant> dormant;
    std::unique_ptr<EspElementNameWeapon> nameWeapon;
    std::unique_ptr<EspElementNades> nades;
    std::unique_ptr<EspElementC4Timer> c4Timer;
    std::unique_ptr<EspElementDefuser> defuser;
    std::unique_ptr<EspElementDangerZone> dangerZone;
};
class EspEntityPlayer : public EspEntityBase {
public:
    using EspEntityBase::EspEntityBase;
    bool IsPlayer() override;
};
class EspEntityEnemy : public EspEntityPlayer {
public:
    using EspEntityPlayer::EspEntityPlayer;
    ~EspEntityEnemy() override = default;
    bool IsEnemy() override;
    gfx::Color GetDefaultBoxColor() override;
};
class EspEntityFriend : public EspEntityPlayer {
public:
    using EspEntityPlayer::EspEntityPlayer;
    ~EspEntityFriend() override = default;
    bool IsEnemy() override;
    gfx::Color GetDefaultBoxColor() override;
};
class EspEntityWeapon : public EspEntityBase {
public:
    using EspEntityBase::EspEntityBase;
    ~EspEntityWeapon() override = default;
    void Build() override;
    bool IsWeapon() override;
    gfx::Color GetDefaultBoxColor() override;
};
}
