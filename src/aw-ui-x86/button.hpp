#pragma once
namespace aw::lua::ui { class LuaScriptsTab; }

#include "object.hpp"

namespace aw::ui {
template<class T, void (T::*method)()>
void ButtonThunk(void* owner) {
    (static_cast<T*>(owner)->*method)();
}

class Button : public Object<Button> {
public:
    static constexpr unsigned int typeId = 1558501467;
    explicit Button(ObjectBase* parent);
    bool AllowVarHelper() override;
    void Update(ObjectUpdate& update) override;
    void SetCallback(void (*fn)(void*), void* arg) { callback = fn; callbackArgument = arg; }
private:
    friend class ConfigurationTab;
    friend class aw::lua::ui::LuaScriptsTab;
    friend class AdvancedTab;
    friend class MessageBox;
    void (*callback)(void*) = nullptr;
    void* callbackArgument = nullptr;
    float hover = 0;
};
} // namespace aw::ui
