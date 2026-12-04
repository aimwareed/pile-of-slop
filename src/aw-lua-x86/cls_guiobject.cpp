#include "cls_guiobject.hpp"
#include "cls_texture.hpp"
#include "gui_value.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/listbox.hpp"
#include "../aw-ui-x86/text.hpp"
#include "../aw-ui-x86/window.hpp"
#include <lua.hpp>

namespace aw::lua {
namespace {
aw::ui::Window* getWindow(GuiObjectHandle* handle) {
    auto* object = handle->Get();
    return object && object->GetType() == aw::ui::Window::typeId ? static_cast<aw::ui::Window*>(object) : nullptr;
}
}

ClsGuiObject::ClsGuiObject() : input(GetModuleMgr()->FindOrCreateModule<hk::InputBase>()),
    gui(GetModuleMgr()->FindOrCreateModule<aw::ui::Context>()) {}

void ClsGuiObject::Init(Context* owner) {
    Class::Init(owner);
    name = "GuiObject";
    metamethods["__tostring"] = Method<ClsGuiObject, &ClsGuiObject::__tostring>;
    AddMethod<&ClsGuiObject::GetName>("GetName");
    AddMethod<&ClsGuiObject::SetName>("SetName");
    AddMethod<&ClsGuiObject::GetValue>("GetValue");
    AddMethod<&ClsGuiObject::SetValue>("SetValue");
    AddMethod<&ClsGuiObject::SetActive>("SetActive");
    AddMethod<&ClsGuiObject::IsActive>("IsActive");
    AddMethod<&ClsGuiObject::IsRestricted>("IsRestricted");
    AddMethod<&ClsGuiObject::SetText>("SetText");
    AddMethod<&ClsGuiObject::SetOpenKey>("SetOpenKey");
    AddMethod<&ClsGuiObject::SetDescription>("SetDescription");
    AddMethod<&ClsGuiObject::SetOptions>("SetOptions");
    AddMethod<&ClsGuiObject::SetPosX>("SetPosX");
    AddMethod<&ClsGuiObject::SetPosY>("SetPosY");
    AddMethod<&ClsGuiObject::SetWidth>("SetWidth");
    AddMethod<&ClsGuiObject::SetHeight>("SetHeight");
    AddMethod<&ClsGuiObject::SetInvisible>("SetInvisible");
    AddMethod<&ClsGuiObject::SetDisabled>("SetDisabled");
    AddMethod<&ClsGuiObject::Remove>("Remove");
    AddMethod<&ClsGuiObject::Reference>("Reference");
    AddMethod<&ClsGuiObject::GetString>("GetString");
    AddMethod<&ClsGuiObject::SetString>("SetString");
    AddMethod<&ClsGuiObject::SetIcon>("SetIcon");
    AddMethod<&ClsGuiObject::Children>("Children");
}

void ClsGuiObject::GetName(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) state.PushString(object->GetName());
}
void ClsGuiObject::__tostring(GuiObjectHandle* handle, State& state) { GetName(handle, state); }
void ClsGuiObject::SetName(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetName(state.GetString(2));
}
void ClsGuiObject::SetDescription(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetDescription(state.GetString(2));
}
void ClsGuiObject::GetValue(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) GetGuiValue(state, object);
}
void ClsGuiObject::SetValue(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) SetGuiValue(state, object);
}
void ClsGuiObject::GetString(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) {
        const auto saved = object->Save();
        std::string_view text = saved;
        if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
            text.remove_prefix(1);
            text.remove_suffix(1);
        }
        state.PushString(text);
    }
}
void ClsGuiObject::SetString(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->LoadChecked(state.GetString(2));
}
void ClsGuiObject::SetText(GuiObjectHandle* handle, State& state) {
    auto* object = handle->Get();
    if (object && object->GetType() == aw::ui::Text::typeId)
        static_cast<aw::ui::Text*>(object)->SetText(state.GetString(2));
}
void ClsGuiObject::IsActive(GuiObjectHandle* handle, State& state) {
    if (auto* window = getWindow(handle)) state.PushBoolean(window->IsActive());
}
void ClsGuiObject::SetActive(GuiObjectHandle* handle, State& state) {
    if (auto* window = getWindow(handle)) window->SetActive(state.GetBoolean(2));
}
void ClsGuiObject::IsRestricted(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) state.PushBoolean(object->GetFlag(aw::ui::ObjectFlag::Restricted));
}
void ClsGuiObject::SetOpenKey(GuiObjectHandle* handle, State& state) {
    auto* window = getWindow(handle);
    if (!window) return;
    if (state.GetType(2) == LUA_TSTRING) {
        auto key = input->GetButton(state.GetString(2).data());
        if (key != hk::Button::None) window->SetOpenKey(key);
    } else {
        const auto key = static_cast<unsigned int>(state.GetInteger(2));
        if (key <= 255) window->SetOpenKey(static_cast<hk::Button>(key));
    }
}
void ClsGuiObject::SetIcon(GuiObjectHandle* handle, State& state) {
    if (auto* window = getWindow(handle)) {
        auto* texture = ClsTexture::GetInstance()->Get(state.L(), 2 + state.GetRetCount());
        if (texture) window->SetIcon(gfx::ResourceRef<gfx::Texture>(texture),
                                     state.GetArgCount() >= 3 ? static_cast<float>(state.GetNumber(3)) : 1.0f);
    }
}
void ClsGuiObject::SetOptions(GuiObjectHandle* handle, State& state) {
    auto* object = handle->Get();
    if (!object) return;
    if (object->GetType() == aw::ui::Listbox::typeId) {
        auto* list = static_cast<aw::ui::Listbox*>(object);
        list->Clear();
        for (int i = 2; i <= state.GetArgCount(); ++i) list->AddEntry(std::string(state.GetString(i)), {});
    } else if (object->GetType() == aw::ui::Combobox::typeId) {
        std::vector<std::string> options;
        for (int i = 2; i <= state.GetArgCount(); ++i) options.emplace_back(state.GetString(i));
        static_cast<aw::ui::Combobox*>(object)->SetOptions(options);
    }
}
void ClsGuiObject::SetPosX(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetPosX(state.GetInteger(2));
}
void ClsGuiObject::SetPosY(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetPosY(state.GetInteger(2));
}
void ClsGuiObject::SetWidth(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetWidth(state.GetInteger(2));
}
void ClsGuiObject::SetHeight(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetHeight(state.GetInteger(2));
}
void ClsGuiObject::SetInvisible(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetFlag(aw::ui::ObjectFlag::Hidden, state.GetBoolean(2), false);
}
void ClsGuiObject::SetDisabled(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) object->SetFlag(aw::ui::ObjectFlag::Disabled, state.GetBoolean(2), false);
}
void ClsGuiObject::Remove(GuiObjectHandle* handle, State&) {
    auto* object = handle->Get();
    if (object && object->GetFlag(aw::ui::ObjectFlag::ScriptCreated)) {
        LibGui::GetInstance()->RemoveObject(*handle);
        *handle = {};
    }
}
void ClsGuiObject::Reference(GuiObjectHandle* handle, State& state) {
    auto* object = handle->Get();
    if (!object) return;
    for (int i = 2; i <= state.GetArgCount(); ++i) {
        object = object->FindChild(state.GetString(i), false);
        if (!object) break;
        if (i == state.GetArgCount()) {
            Push(state, LibGui::GetInstance()->AddObject(object, false));
            return;
        }
    }
    state.Error("GUI reference not found");
}

void ClsGuiObject::Children(GuiObjectHandle* handle, State& state) {
    if (auto* object = handle->Get()) {
        Push(state, LibGui::GetInstance()->AddObject(object, false));
        state.PushInteger(0);
        state.PushClosure(GuiObjectChildrenIter, 2);
    }
}
int GuiObjectChildrenIter(lua_State* lua) {
    State state(lua);
    auto* handle = ClsGuiObject::GetInstance()->Get(lua, state.UpvalueIndex(1));
    auto* parent = handle ? handle->Get() : nullptr;
    const int index = state.GetInteger(state.UpvalueIndex(2));
    if (parent && index >= 0 && static_cast<std::size_t>(index) < parent->GetChildren().size()) {
        auto* child = parent->GetChildren()[index];
        ClsGuiObject::Push(state, LibGui::GetInstance()->AddObject(child, false));
        state.PushInteger(index + 1);
        state.Replace(state.UpvalueIndex(2));
    }
    return state.GetRetCount();
}
} // namespace aw::lua
