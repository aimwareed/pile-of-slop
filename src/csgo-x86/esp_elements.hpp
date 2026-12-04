#pragma once
#include "esp_element_base.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include <map>

namespace aw::csgo::sdk { class PlantedC4; }
namespace aw::csgo::mod {
namespace impl { class EspInferno; }
class EspElementBox : public EspElementBase {
public:
    explicit EspElementBox(EspEntityBase* owner);
    ~EspElementBox() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
    bool IsPrecision();
    void SetColor(gfx::Color color);
    friend class EspEntityWeapon;
private:
    std::unique_ptr<aw::ui::Combobox> mode;
    std::unique_ptr<aw::ui::Checkbox> precision;
};

class EspElementAmmo : public EspElementBase {
public:
    explicit EspElementAmmo(EspEntityBase* owner);
    ~EspElementAmmo() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementNamePlayer : public EspElementBase {
public:
    explicit EspElementNamePlayer(EspEntityBase* owner);
    ~EspElementNamePlayer() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementWeapon : public EspElementBase {
public:
    explicit EspElementWeapon(EspEntityBase* owner);
    ~EspElementWeapon() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Combobox> mode;
    std::unique_ptr<aw::ui::Multibox> filter;
    std::unique_ptr<aw::ui::Checkbox> active, inventory, nades;
};

class EspElementSkeleton : public EspElementBase {
public:
    explicit EspElementSkeleton(EspEntityBase* owner);
    ~EspElementSkeleton() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementHealth : public EspElementBase {
public:
    explicit EspElementHealth(EspEntityBase* owner);
    ~EspElementHealth() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Multibox> group;
    std::unique_ptr<aw::ui::Checkbox> bar, number;
    std::unique_ptr<aw::ui::ColorPicker> fullColor, emptyColor;
};

class EspElementArmor : public EspElementBase {
public:
    explicit EspElementArmor(EspEntityBase* owner);
    ~EspElementArmor() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementMoney : public EspElementBase {
public:
    explicit EspElementMoney(EspEntityBase* owner);
    ~EspElementMoney() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementPing : public EspElementBase {
public:
    explicit EspElementPing(EspEntityBase* owner);
    ~EspElementPing() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementFlags : public EspElementBase {
public:
    explicit EspElementFlags(EspEntityBase* owner);
    ~EspElementFlags() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    struct Option {
        std::unique_ptr<aw::ui::Checkbox> check;
        std::unique_ptr<aw::ui::ColorPicker> color;
    };
    std::unique_ptr<aw::ui::Multibox> group;
    Option defusing, planting, scoped, reloading, flashed, hasDefuser, hasC4;
    Option unused, fakeDucking, lagComp, tickBase;
};

class EspElementBarrel : public EspElementBase {
public:
    explicit EspElementBarrel(EspEntityBase* owner);
    ~EspElementBarrel() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementDormant : public EspElementBase {
public:
    explicit EspElementDormant(EspEntityBase* owner);
    ~EspElementDormant() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementNameWeapon : public EspElementBase {
public:
    explicit EspElementNameWeapon(EspEntityBase* owner);
    ~EspElementNameWeapon() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Combobox> mode;
};

class EspElementNades : public EspElementBase {
    friend class impl::EspInferno;
public:
    explicit EspElementNades(EspEntityBase* owner);
    ~EspElementNades() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
    void AddDecoyToTracker(int index, float time);
    void UpdateDecoyTracker();
private:
    std::map<int, float> decoyTimes;
    std::unique_ptr<aw::ui::Multibox> group;
    std::unique_ptr<aw::ui::Checkbox> name, icon, timer;
};

class EspElementC4Timer : public EspElementBase {
public:
    explicit EspElementC4Timer(EspEntityBase* owner);
    ~EspElementC4Timer() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
    void DrawC4Timer(EspBuilder& builder, sdk::PlantedC4* entity, float x, float y);
    void DrawTimerCircle(gfx::RenderContext* context, float x, float y, float radius, float thickness, float fraction, gfx::Color color);
};

class EspElementDefuser : public EspElementBase {
public:
    explicit EspElementDefuser(EspEntityBase* owner);
    ~EspElementDefuser() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
private:
    std::unique_ptr<aw::ui::Checkbox> enabled;
};

class EspElementDangerZone : public EspElementBase {
public:
    explicit EspElementDangerZone(EspEntityBase* owner);
    ~EspElementDangerZone() override;
    void Render(EspBuilder& builder) override;
    bool IsEnabled() override;
    bool IsDzItems();
    bool IsDzTurret();
private:
    std::unique_ptr<aw::ui::Checkbox> items, turret;
};
}
