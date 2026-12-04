#pragma once
#include "tab.hpp"
#include "groupbox.hpp"
#include "keybox.hpp"
#include "checkbox.hpp"
#include "button.hpp"
#include "combobox.hpp"
#include <memory>

namespace aw::ui {
class AdvancedTab : public Tab {
public:
    explicit AdvancedTab(ObjectBase* parent);
    ~AdvancedTab() override;
    void OpenSettingsFolder();
    void ApplyDpiScale();
    void Update(ObjectUpdate& update) override;
    void UpdateBinds();
    bool ShowConfirmations() const;
private:
    std::unique_ptr<Groupbox> general;
    std::unique_ptr<Keybox> menuKey, consoleKey;
    std::unique_ptr<Checkbox> confirmations;
    std::unique_ptr<Button> folder;
    std::unique_ptr<Groupbox> ui;
    std::unique_ptr<Combobox> scale, showBinds;
};
} // namespace aw::ui
