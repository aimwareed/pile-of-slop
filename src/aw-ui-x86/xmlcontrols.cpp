#include "xmlobject.hpp"
#include "button.hpp"
#include "checkbox.hpp"
#include "colorpicker.hpp"
#include "combobox.hpp"
#include "editbox.hpp"
#include "groupbox.hpp"
#include "keybox.hpp"
#include "listbox.hpp"
#include "multibox.hpp"
#include "radio.hpp"
#include "slider.hpp"
#include "tab.hpp"
#include "tablist.hpp"
#include "text.hpp"
#include "window.hpp"
#include "../aw-core-x86/string.hpp"

#include <cstdlib>
#include <new>

namespace aw::ui {
XMLObject::Factories& XMLObject::ObjectList() {
    static Factories list;
    return list;
}

XMLObject::Attributes& XMLObject::AttribList() {
    static Attributes list;
    return list;
}

XMLObjectFnHolder::XMLObjectFnHolder(const std::string& key, XMLObject::Factory create) {
    XMLObject::ObjectList()[key] = create;
}

XMLObjectFnHolder::XMLObjectFnHolder(const std::string& key, XMLObject::Attribute apply) {
    XMLObject::AttribList()[key].push_back(apply);
}

void SetAttribValue(ObjectBase* object, const char* text) {
    object->Load(text);
    object->SetDefault();
}

template<class T, void (T::*set)(std::string_view)>
void SetAttribString(ObjectBase* object, const char* text) {
    if (object) (static_cast<T*>(object)->*set)(text);
}

template<class T, void (T::*set)(int)>
void SetAttribCoord(ObjectBase* object, const char* text) {
    if (object) (static_cast<T*>(object)->*set)(aw::AnsiLowerCompare(text, "auto") ?
        std::numeric_limits<int>::min() : std::atoi(text));
}

template<class T, void (T::*set)(float)>
void SetAttribFloat(ObjectBase* object, const char* text) {
    if (object->GetType() == T::typeId) (static_cast<T*>(object)->*set)(static_cast<float>(std::atof(text)));
}

template<class T, void (T::*set)(bool)>
void SetAttribBool(ObjectBase* object, const char* text) {
    if (object->GetType() == T::typeId)
        (static_cast<T*>(object)->*set)(*text == '1' || aw::AnsiLowerCompare(text, "on") || aw::AnsiLowerCompare(text, "true"));
}

template<class T, void (T::*set)(const std::vector<std::string>&)>
void SetAttribOptions(ObjectBase* object, const char* text) {
    if (object->GetType() != T::typeId) return;
    std::vector<std::string> options;
    std::string option;
    bool quoted = false;
    for (; *text; ++text) {
        if (*text == '"') {
            if (quoted) {
                options.push_back(option);
                option.clear();
            }
            quoted = !quoted;
        } else if (quoted) {
            option.push_back(*text);
        }
    }
    (static_cast<T*>(object)->*set)(options);
}

template<class T> ObjectBase* createWidget(ObjectBase* parent) {
    return new (std::nothrow) T(parent);
}

XMLObjectFnHolder obj_Button("Button", createWidget<Button>);
XMLObjectFnHolder obj_Checkbox("Checkbox", createWidget<Checkbox>);
XMLObjectFnHolder obj_ColorPicker("ColorPicker", createWidget<ColorPicker>);
XMLObjectFnHolder obj_Combobox("Combobox", createWidget<Combobox>);
XMLObjectFnHolder obj_Editbox("Editbox", createWidget<Editbox>);
XMLObjectFnHolder obj_Groupbox("Groupbox", createWidget<Groupbox>);
XMLObjectFnHolder obj_Keybox("Keybox", createWidget<Keybox>);
XMLObjectFnHolder obj_Multibox("Multibox", createWidget<Multibox>);
XMLObjectFnHolder obj_Radio("Radio", createWidget<Radio>);
XMLObjectFnHolder obj_Slider("Slider", createWidget<Slider>);
XMLObjectFnHolder obj_Tab("Tab", createWidget<Tab>);
XMLObjectFnHolder obj_Tablist("Tablist", createWidget<Tablist>);
XMLObjectFnHolder obj_Text("Text", createWidget<Text>);
XMLObjectFnHolder obj_Window("Window", createWidget<Window>);
XMLObjectFnHolder obj_Listbox("Listbox", createWidget<Listbox>);

XMLObjectFnHolder attr_value("value", SetAttribValue);
XMLObjectFnHolder attr_name("name", SetAttribString<ObjectBase, &ObjectBase::SetName>);
XMLObjectFnHolder attr_var("var", SetAttribString<ObjectBase, &ObjectBase::SetShortName>);
XMLObjectFnHolder attr_desc("desc", SetAttribString<ObjectBase, &ObjectBase::SetDescription>);
XMLObjectFnHolder attr_x("x", SetAttribCoord<ObjectBase, &ObjectBase::SetPosX>);
XMLObjectFnHolder attr_y("y", SetAttribCoord<ObjectBase, &ObjectBase::SetPosY>);
XMLObjectFnHolder attr_width("width", SetAttribCoord<ObjectBase, &ObjectBase::SetWidth>);
XMLObjectFnHolder attr_height("height", SetAttribCoord<ObjectBase, &ObjectBase::SetHeight>);
XMLObjectFnHolder attr_min("min", SetAttribFloat<Slider, &Slider::SetMin>);
XMLObjectFnHolder attr_max("max", SetAttribFloat<Slider, &Slider::SetMax>);
XMLObjectFnHolder attr_step("step", SetAttribFloat<Slider, &Slider::SetStep>);
XMLObjectFnHolder attr_active("active", SetAttribBool<Window, &Window::SetActive>);
XMLObjectFnHolder attr_options_combobox("options", SetAttribOptions<Combobox, &Combobox::SetOptions>);
XMLObjectFnHolder attr_options_radio("options", SetAttribOptions<Radio, &Radio::SetOptions>);
XMLObjectFnHolder attr_options_listbox("options", SetAttribOptions<Listbox, &Listbox::SetOptions>);
} // namespace aw::ui
