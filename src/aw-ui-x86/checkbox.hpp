#pragma once
namespace aw::csgo::ui { class VisualsSkins; }
#include "checkbutton.hpp"
#include "object.hpp"

namespace aw::ui {
class Checkbox : public Object<Checkbox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-542208437);
    explicit Checkbox(ObjectBase* parent);
    void Update(ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view value) override;
    bool GetValue() const { return button.checked; }
    void SetValue(bool value) {
        button.checked = value;
        button.checkAmount = static_cast<float>(value);
    }
    void Reset() override;
    void SetDefault() override;
private:
    friend class aw::csgo::ui::VisualsSkins;
    friend class TabNavigationBase;
    friend class AdvancedTab;
    friend class ActiveBinds;
    friend class Multibox;
    bool defaultValue = false;
    component::CheckButton button;
    unsigned int state192 = 0;
};
} // namespace aw::ui
