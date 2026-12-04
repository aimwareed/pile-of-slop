#pragma once
#include "menu_controls.hpp"
#include "weapongroupbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include <new>
#include <utility>

namespace aw::csgo::ui {
template<class Parent>
std::unique_ptr<WeaponGroupbox> MakeWeaponGroupbox(Parent&& parent) {
    return std::unique_ptr<WeaponGroupbox>(new (std::nothrow) WeaponGroupbox(std::forward<Parent>(parent)));
}
}

namespace aw::csgo::ui::detail {
template<class Parent>
std::unique_ptr<WeaponGroupbox> makeWeaponGroup(Parent&& parent, aw::ui::Rect rect, const char* name,
                                               const char* key, WeaponType category = Pistol) {
    auto group = MakeWeaponGroupbox(std::forward<Parent>(parent));
    group->SetRect(rect);
    group->SetName(name, key);
    group->selected = group->defaultCategory = category;
    return group;
}

inline std::unique_ptr<aw::ui::Slider> makeSlider(aw::ui::ObjectBase* parent, const char* name, const char* key,
        const char* description, float low, float high, float step, float value,
        void (*format)(aw::ui::Slider*, char*) = aw::ui::SliderFormatDefault) {
    auto slider = makeControl<aw::ui::Slider>(parent, name, key, description);
    slider->SetRange(low, high, step);
    slider->SetDefaultValue(value);
    slider->SetFormat(format);
    return slider;
}
}
