#include "gui_value.hpp"
#include "state.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/editbox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../aw-ui-x86/window.hpp"
#include <algorithm>

namespace aw::lua {
void GetGuiValue(State& state, aw::ui::ObjectBase* object) {
    using namespace aw::ui;
    switch (object->GetType()) {
    case Slider::typeId:
        state.PushNumber(static_cast<Slider*>(object)->GetValue());
        break;
    case ColorPicker::typeId: {
        const auto color = static_cast<ColorPicker*>(object)->GetValue();
        state.PushInteger(color.r);
        state.PushInteger(color.g);
        state.PushInteger(color.b);
        state.PushInteger(color.a);
        break;
    }
    case Window::typeId:
        state.PushInteger(object->GetRect().x);
        state.PushInteger(object->GetRect().y);
        break;
    case Listbox::typeId:
        state.PushInteger(static_cast<Listbox*>(object)->GetSelected());
        break;
    case Keybox::typeId:
        state.PushInteger(static_cast<int>(static_cast<Keybox*>(object)->GetValue()));
        break;
    case Combobox::typeId:
        state.PushInteger(static_cast<Combobox*>(object)->GetValue());
        break;
    case Checkbox::typeId:
        state.PushBoolean(static_cast<Checkbox*>(object)->GetValue());
        break;
    case Editbox::typeId:
        state.PushString(static_cast<Editbox*>(object)->GetText());
        break;
    default:
        state.PushString(object->Save());
        break;
    }
}

void SetGuiValue(State& state, aw::ui::ObjectBase* object) {
    using namespace aw::ui;
    if (state.GetArgCount() < 2) return;
    if (object->GetFlag(ObjectFlag::Restricted)) {
        state.Error((object->GetFullName() + " is restricted.").c_str());
        return;
    }
    switch (object->GetType()) {
    case Slider::typeId:
        static_cast<Slider*>(object)->SetValue(static_cast<float>(state.GetNumber(2)));
        break;
    case ColorPicker::typeId: {
        gfx::Color color{255, 255, 255, 255};
        if (state.GetArgCount() >= 4) {
            color.r = static_cast<uint8_t>(state.GetInteger(2));
            color.g = static_cast<uint8_t>(state.GetInteger(3));
            color.b = static_cast<uint8_t>(state.GetInteger(4));
            if (state.GetArgCount() >= 5) color.a = static_cast<uint8_t>(state.GetInteger(5));
        }
        static_cast<ColorPicker*>(object)->SetValue(color);
        break;
    }
    case Window::typeId:
        if (state.GetArgCount() >= 3) object->SetPos(state.GetInteger(2), state.GetInteger(3));
        break;
    case Listbox::typeId: {
        auto* list = static_cast<Listbox*>(object);
        int index = state.GetInteger(2);
        const int last = static_cast<int>(list->GetEntries().size()) - 1;
        list->SetSelected(index > last ? last : std::max(0, index));
        break;
    }
    case Keybox::typeId:
        static_cast<Keybox*>(object)->SetValue(static_cast<hk::Button>(std::clamp(state.GetInteger(2), 0, 255)));
        break;
    case Combobox::typeId:
        static_cast<Combobox*>(object)->SetValue(state.GetInteger(2));
        break;
    case Checkbox::typeId:
        static_cast<Checkbox*>(object)->SetValue(state.GetBoolean(2));
        break;
    case Editbox::typeId:
        static_cast<Editbox*>(object)->SetText(state.GetString(2));
        break;
    default:
        object->Load(state.GetString(2));
        break;
    }
}
} // namespace aw::lua
