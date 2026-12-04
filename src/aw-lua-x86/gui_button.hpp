#pragma once
#include "reference.hpp"
#include "../aw-ui-x86/button.hpp"

namespace aw::lua {
class Context;
class GuiButton : public aw::ui::Button {
public:
    GuiButton(aw::ui::ObjectBase* parent, Context* owner, Reference&& click);
    void LuaCallback();
private:
    Context* owner;
    Reference click;
};
} // namespace aw::lua
