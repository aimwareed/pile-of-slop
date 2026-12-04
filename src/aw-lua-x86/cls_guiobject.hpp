#pragma once
#include "class.hpp"
#include "lib_gui.hpp"
namespace aw::hk { class InputBase; }
namespace aw::lua {
int GuiObjectChildrenIter(lua_State* lua);
class ClsGuiObject : public Class<ClsGuiObject, GuiObjectHandle, true> {
public:
    ClsGuiObject();
    void Init(Context* owner) override;
    void GetName(GuiObjectHandle* handle, State& state);
    void SetName(GuiObjectHandle* handle, State& state);
    void GetValue(GuiObjectHandle* handle, State& state);
    void SetValue(GuiObjectHandle* handle, State& state);
    void SetActive(GuiObjectHandle* handle, State& state);
    void IsActive(GuiObjectHandle* handle, State& state);
    void IsRestricted(GuiObjectHandle* handle, State& state);
    void SetText(GuiObjectHandle* handle, State& state);
    void SetOpenKey(GuiObjectHandle* handle, State& state);
    void SetDescription(GuiObjectHandle* handle, State& state);
    void SetOptions(GuiObjectHandle* handle, State& state);
    void SetPosX(GuiObjectHandle* handle, State& state);
    void SetPosY(GuiObjectHandle* handle, State& state);
    void SetWidth(GuiObjectHandle* handle, State& state);
    void SetHeight(GuiObjectHandle* handle, State& state);
    void SetInvisible(GuiObjectHandle* handle, State& state);
    void SetDisabled(GuiObjectHandle* handle, State& state);
    void Remove(GuiObjectHandle* handle, State& state);
    void Reference(GuiObjectHandle* handle, State& state);
    void GetString(GuiObjectHandle* handle, State& state);
    void SetString(GuiObjectHandle* handle, State& state);
    void SetIcon(GuiObjectHandle* handle, State& state);
    void Children(GuiObjectHandle* handle, State& state);
    void __tostring(GuiObjectHandle* handle, State& state);
private:
    hk::InputBase* input;
    aw::ui::Context* gui;
};
} // namespace aw::lua
