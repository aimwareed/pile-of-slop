#pragma once
#include "library.hpp"
#include <unordered_map>
#include <vector>

namespace aw::ui { class Context; class ObjectBase; class Tablist; }
namespace aw::lua {
class LibGui;
class GuiObjectHandle {
public:
    GuiObjectHandle() = default;
    GuiObjectHandle(LibGui* owner, int index);
    aw::ui::ObjectBase* Get() const;
    LibGui* owner = nullptr;
    int index = -1;
};

struct GuiObject {
    aw::ui::ObjectBase* object;
    bool owned;
};

aw::ui::Tablist* RecursiveFindTablist(aw::ui::ObjectBase* root);

class LibGui : public Library<LibGui> {
public:
    void Init(Context* owner) override;
    GuiObjectHandle AddObject(aw::ui::ObjectBase* object, bool owned);
    aw::ui::ObjectBase* GetObject(int index);
    void RemoveObject(GuiObjectHandle handle);
protected:
    void OnLoadScript(LoadScript& event) override;
    void OnIsScriptRunning(IsScriptRunning& event) override;
    void OnUnloadScript(UnloadScript& event) override;
    GuiObjectHandle RegisterObject(const std::string& script, aw::ui::ObjectBase* object);
    void UnregisterObject(GuiObjectHandle handle);
    void Reference(State& state);
    void GetValue(State& state);
    void SetValue(State& state);
    void Command(State& state);
    void Window(State& state);
    void Tab(State& state);
    void Groupbox(State& state);
    void Multibox(State& state);
    void Button(State& state);
    void Checkbox(State& state);
    void ColorPicker(State& state);
    void Combobox(State& state);
    void Custom(State& state);
    void Editbox(State& state);
    void Keybox(State& state);
    void Listbox(State& state);
    void Slider(State& state);
    void Text(State& state);
    void XML(State& state);
private:
    aw::ui::ObjectBase* FindVariable(State& state);
    void ReturnControl(State& state, aw::ui::ObjectBase* control);
    aw::ui::Context* gui = nullptr;
    std::unordered_map<std::string, std::vector<GuiObjectHandle>> scripts;
    std::vector<GuiObject> objects;
};
} // namespace aw::lua
