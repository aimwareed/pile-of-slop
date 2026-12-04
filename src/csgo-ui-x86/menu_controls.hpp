#pragma once
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include <memory>

namespace aw::csgo::ui::detail {
template<typename T>
std::unique_ptr<T> makeControl(aw::ui::ObjectBase* parent, const char* name, const char* key,
                               const char* description = nullptr) {
    auto control = std::make_unique<T>(parent);
    control->SetName(name, key);
    if (description) control->SetDescription(description);
    return control;
}

inline std::unique_ptr<aw::ui::Groupbox> makeGroup(aw::ui::ObjectBase* parent, aw::ui::Rect rect,
                                                    const char* name, const char* key = nullptr) {
    auto group = std::make_unique<aw::ui::Groupbox>(parent);
    group->SetRect(rect);
    if (key) group->SetName(name, key);
    else group->SetName(name);
    return group;
}

inline void setChecked(aw::ui::Checkbox& checkbox, bool value) {
    checkbox.SetValue(value);
    checkbox.SetDefault();
}
}
