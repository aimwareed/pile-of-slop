#pragma once
#include "tabnavigationbase.hpp"
#include "../aw-core-x86/typedobject.hpp"

namespace aw::ui {
class AdvancedTab;
class SettingsTab : public TabNavigationBase {
public:
    explicit SettingsTab(ObjectBase* parent);
    ~SettingsTab() override;
};
struct SettingsNavTabs : aw::TypedObject<SettingsNavTabs, aw::CallbackVars> {
    SettingsTab* settings;
};
struct SettingsAdvancedTab : aw::TypedObject<SettingsAdvancedTab, aw::CallbackVars> {
    AdvancedTab* tab;
};
} // namespace aw::ui
