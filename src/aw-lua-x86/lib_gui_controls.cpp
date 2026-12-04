#include "lib_gui.hpp"
#include "cls_guiobject.hpp"
#include "gui_button.hpp"
#include "gui_custom.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/colorpicker.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/editbox.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include "../aw-ui-x86/keybox.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../aw-ui-x86/multibox.hpp"
#include "../aw-ui-x86/slider.hpp"
#include "../aw-ui-x86/tab.hpp"
#include "../aw-ui-x86/tablist.hpp"
#include "../aw-ui-x86/text.hpp"
#include "../aw-ui-x86/window.hpp"
#include <algorithm>
#include <limits>

namespace aw::lua {
namespace {
constexpr int automatic = std::numeric_limits<int>::min();

aw::ui::ObjectBase* getParent(State& state) {
    auto* handle = ClsGuiObject::GetInstance()->Get(state.L(), 1 + state.GetRetCount());
    return handle ? handle->Get() : nullptr;
}
}

void LibGui::Window(State& state) {
    if (state.GetArgCount() != 6) return;
    auto* window = new aw::ui::Window(gui);
    window->SetName(state.GetString(2), state.GetString(1));
    window->SetRect(state.GetInteger(3), state.GetInteger(4), state.GetInteger(5), state.GetInteger(6));
    window->SetActive(true);
    ReturnControl(state, window);
}
void LibGui::Tab(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() < 3) return;
    if (auto* list = RecursiveFindTablist(parent)) {
        auto* tab = new aw::ui::Tab(list);
        tab->SetName(state.GetString(3), state.GetString(2));
        tab->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);
        ReturnControl(state, tab);
    }
}
void LibGui::Groupbox(State& state) {
    auto* parent = getParent(state);
    const int count = state.GetArgCount();
    if (!parent || count < 2) return;
    auto* box = new aw::ui::Groupbox(parent);
    box->SetName(state.GetString(2));
    box->SetRect(count >= 4 ? state.GetInteger(3) : 0, count >= 4 ? state.GetInteger(4) : automatic,
                 count >= 5 ? state.GetInteger(5) : aw::ui::detail::subtractPixels(parent->GetRect().w, 32),
                 count >= 6 ? state.GetInteger(6) : automatic);
    ReturnControl(state, box);
}
void LibGui::Multibox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 2) return;
    auto* box = new aw::ui::Multibox(parent);
    box->SetName(state.GetString(2));
    ReturnControl(state, box);
}
void LibGui::Text(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 2) return;
    auto* text = new aw::ui::Text(parent);
    text->SetText(state.GetString(2));
    ReturnControl(state, text);
}
void LibGui::Checkbox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 4) return;
    auto* box = new aw::ui::Checkbox(parent);
    box->SetName(state.GetString(3), state.GetString(2));
    box->SetValue(state.GetBoolean(4));
    box->SetDefault();
    ReturnControl(state, box);
}
void LibGui::Slider(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() < 6) return;
    auto* slider = new aw::ui::Slider(parent);
    slider->SetName(state.GetString(3), state.GetString(2));
    slider->SetRange(state.GetNumber(5), state.GetNumber(6), state.GetArgCount() >= 7 ? state.GetNumber(7) : 1);
    slider->SetDefaultValue(state.GetNumber(4));
    ReturnControl(state, slider);
}
void LibGui::Keybox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 4) return;
    auto* box = new aw::ui::Keybox(parent);
    box->SetName(state.GetString(3), state.GetString(2));
    box->SetValue(static_cast<hk::Button>(std::clamp(state.GetInteger(4), 0, 255)));
    box->SetDefault();
    ReturnControl(state, box);
}
void LibGui::Editbox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 3) return;
    auto* box = new aw::ui::Editbox(parent);
    box->SetName(state.GetString(3), state.GetString(2));
    ReturnControl(state, box);
}
void LibGui::Combobox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() < 4) return;
    auto* box = new aw::ui::Combobox(parent);
    box->SetName(state.GetString(3), state.GetString(2));
    std::vector<std::string> options;
    for (int i = 4; i <= state.GetArgCount(); ++i) options.emplace_back(state.GetString(i));
    box->SetOptions(options);
    ReturnControl(state, box);
}
void LibGui::Listbox(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() < 3) return;
    auto* box = new aw::ui::Listbox(parent);
    box->SetName("", state.GetString(2));
    box->SetRect(automatic, automatic, box->GetRect().w, state.GetInteger(3));
    for (int i = 4; i <= state.GetArgCount(); ++i) box->AddEntry(std::string(state.GetString(i)), {});
    ReturnControl(state, box);
}
void LibGui::ColorPicker(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() < 6) return;
    auto* picker = new aw::ui::ColorPicker(parent);
    picker->SetName(state.GetString(3), state.GetString(2));
    gfx::Color color{state.Get<unsigned char>(4), state.Get<unsigned char>(5),
                     state.Get<unsigned char>(6), 255};
    if (state.GetArgCount() >= 7) color.a = state.Get<unsigned char>(7);
    picker->SetValue(color);
    ReturnControl(state, picker);
}
void LibGui::Button(State& state) {
    auto* parent = getParent(state);
    if (!parent || state.GetArgCount() != 3) return;
    auto* button = new GuiButton(parent, context, aw::lua::Reference(state.L(), 3));
    button->SetName(state.GetString(2));
    ReturnControl(state, button);
}
void LibGui::Custom(State& state) {
    auto* parent = getParent(state);
    const int count = state.GetArgCount();
    if (!parent || count < 3) return;
    auto callback = [&](int i) { return count >= i ? aw::lua::Reference(state.L(), i) : aw::lua::Reference{}; };
    auto* custom = new GuiCustom(parent, context, state.GetString(2), state.GetInteger(3),
                                 count >= 4 ? state.GetInteger(4) : 0,
                                 count >= 5 ? state.GetInteger(5) : aw::ui::detail::subtractPixels(parent->GetRect().w, 32),
                                 count >= 6 ? state.GetInteger(6) : 32, callback(7), callback(8), callback(9));
    ReturnControl(state, custom);
}
} // namespace aw::lua
