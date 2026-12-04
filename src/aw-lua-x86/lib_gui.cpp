#include "lib_gui.hpp"
#include "cls_guiobject.hpp"
#include "gui_value.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-ui-x86/console.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/settingstab.hpp"
#include "../aw-ui-x86/xmldocument.hpp"

namespace aw::lua {
void LibGui::Init(Context* owner) {
    LibraryBase::Init(owner);
    gui = GetModuleMgr()->FindModule<aw::ui::Context>();
    BeginTable("gui");
    AddCFunction("Reference", BindThunk<&LibGui::Reference>);
    AddCFunction("GetValue", BindThunk<&LibGui::GetValue>);
    AddCFunction("SetValue", BindThunk<&LibGui::SetValue>);
    AddCFunction("Command", BindThunk<&LibGui::Command>);
    AddCFunction("Checkbox", BindThunk<&LibGui::Checkbox>);
    AddCFunction("Slider", BindThunk<&LibGui::Slider>);
    AddCFunction("Combobox", BindThunk<&LibGui::Combobox>);
    AddCFunction("Keybox", BindThunk<&LibGui::Keybox>);
    AddCFunction("Editbox", BindThunk<&LibGui::Editbox>);
    AddCFunction("Text", BindThunk<&LibGui::Text>);
    AddCFunction("Groupbox", BindThunk<&LibGui::Groupbox>);
    AddCFunction("Window", BindThunk<&LibGui::Window>);
    AddCFunction("ColorPicker", BindThunk<&LibGui::ColorPicker>);
    AddCFunction("Multibox", BindThunk<&LibGui::Multibox>);
    AddCFunction("Button", BindThunk<&LibGui::Button>);
    AddCFunction("Custom", BindThunk<&LibGui::Custom>);
    AddCFunction("Tab", BindThunk<&LibGui::Tab>);
    AddCFunction("Listbox", BindThunk<&LibGui::Listbox>);
    AddCFunction("XML", BindThunk<&LibGui::XML>);
    EndTable();
}

void LibGui::Reference(State& state) {
    auto* manager = gui->LockObjects();
    auto* menu = manager->FindObject("menu");
    auto* object = menu;
    for (int i = 1; object && i <= state.GetArgCount(); ++i) {
        const auto key = state.GetString(i);
        if (i == 1 && AnsiLowerCompare(key, "MENU")) break;
        object = object->FindChild(key, false);
    }
    GuiObjectHandle handle;
    if (object) {
        handle = AddObject(object, false);
    } else if (menu) {
        auto* settings = static_cast<aw::ui::SettingsTab*>(menu->FindChildByName("Settings", false));
        auto* nav = settings ? settings->GetNavigation() : nullptr;
        if (nav) {
            const auto* script = state.GetScriptName();
            if (auto* existing = nav->FindChild(script, false)) handle = AddObject(existing, false);
            else {
                auto* tab = new aw::ui::Tab(nav);
                tab->SetName(script);
                handle = RegisterObject(script, tab);
            }
        }
    }
    gui->UnlockObjects();
    if (!handle.owner) { state.Error("GUI reference not found"); return; }
    state.Push(&handle);
}

aw::ui::ObjectBase* LibGui::FindVariable(State& state) {
    auto name = state.Get<std::string_view>(1);
    auto* object = gui->objectMgr->FindObject(name);
    if (!object) state.Error("GUI variable \"{}\" not found", name);
    return object;
}
void LibGui::GetValue(State& state) {
    if (state.GetArgCount() >= 1) GetGuiValue(state, FindVariable(state));
}
void LibGui::SetValue(State& state) {
    if (state.GetArgCount() >= 2) SetGuiValue(state, FindVariable(state));
}
void LibGui::Command(State& state) {
    if (state.GetArgCount() < 1) return;
    auto command = state.GetString(1);
    if (auto* console = gui->GetConsole()) console->ExecuteCommand(command.data(), 0);
}
void LibGui::ReturnControl(State& state, aw::ui::ObjectBase* control) {
    auto handle = RegisterObject(state.GetScriptName(), control);
    state.Push(&handle);
}
void LibGui::XML(State& state) {
    aw::ui::ObjectBase* parent = gui->objectMgr;
    int index = 1;
    if (state.GetArgCount() > 1) {
        auto* handle = ClsGuiObject::GetInstance()->Get(state.L(), 1);
        if (auto* object = handle ? handle->Get() : nullptr) parent = object;
        index = 2;
    }
    std::string xml(state.GetString(index));
    if (xml.empty()) return;
    auto* document = new aw::ui::XMLDocument(parent);
    ReturnControl(state, document);
    document->Process(std::move(xml));
}
} // namespace aw::lua
