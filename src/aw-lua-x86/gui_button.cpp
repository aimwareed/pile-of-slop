#include "gui_button.hpp"
#include "context.hpp"
#include "state.hpp"
#include <utility>

namespace aw::lua {
GuiButton::GuiButton(aw::ui::ObjectBase* parent, Context* owner, Reference&& click)
    : Button(parent), owner(owner), click(std::move(click)) {
    SetCallback(aw::ui::ButtonThunk<GuiButton, &GuiButton::LuaCallback>, this);
}
void GuiButton::LuaCallback() {
    State state(owner->Lock());
    click.Push();
    state.Call(0);
    owner->Unlock();
}
} // namespace aw::lua
