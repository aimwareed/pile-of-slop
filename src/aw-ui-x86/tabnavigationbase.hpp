#pragma once
namespace aw::csgo::mod::impl { class CommonUI; }
#include "tab.hpp"
#include "tablist.hpp"
#include "checkbox.hpp"

namespace aw::lua { class Context; }
namespace aw::ui {
class TabNavigationBase : public Tab {
    friend class aw::csgo::mod::impl::CommonUI;
public:
    explicit TabNavigationBase(ObjectBase* parent);
    ~TabNavigationBase() override;
    Tablist* GetNavigation() const { return navigation.get(); }
    bool IsMasterEnabled() const { return master && master->GetValue(); }
    bool IsMasterActive();
    void AddMasterSwitch();
    void Update(ObjectUpdate& update) override;
protected:
    friend class aw::lua::Context;
    std::unique_ptr<Tablist> navigation;
    std::vector<std::unique_ptr<Tab>> tabs;
    std::unique_ptr<Checkbox> master;
};
} // namespace aw::ui
