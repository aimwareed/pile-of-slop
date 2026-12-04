#include "gui_custom.hpp"
#include "context.hpp"
#include "state.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include <lua.hpp>
#include <utility>

namespace aw::lua {
GuiCustom::GuiCustom(aw::ui::ObjectBase* parent, Context* owner, std::string_view key,
                     short x, short y, short width, short height, Reference&& update, Reference&& save, Reference&& load)
    : Object(parent), owner(owner), updateFn(std::move(update)), saveFn(std::move(save)), loadFn(std::move(load)) {
    SetName({}, key);
    SetRect(x, y, width, height);
}

void GuiCustom::Update(aw::ui::ObjectUpdate& update) {
    if (updateFn.RegistryIndex() == LUA_REFNIL) return;
    const aw::ui::Rect box = CalcRect(update);
    const int bottom = aw::ui::detail::addPixels(box.y, box.h);
    State state(owner->Lock());
    updateFn.Push();
    state.PushInteger(box.x);
    state.PushInteger(box.y);
    state.PushInteger(aw::ui::detail::addPixels(box.x, box.w));
    state.PushInteger(bottom);
    state.PushBoolean(!update.cursor.IsInvalid());
    state.Call(0);
    owner->Unlock();
    update.origin = {box.x, bottom};
}

std::string GuiCustom::Save() {
    if (saveFn.RegistryIndex() == LUA_REFNIL) return {};
    State state(owner->Lock());
    saveFn.Push();
    state.Call(1);
    std::string result(luaL_optstring(state.L(), -1, ""));
    lua_pop(state.L(), 1);
    owner->Unlock();
    return result;
}

void GuiCustom::Load(std::string_view text) {
    if (loadFn.RegistryIndex() == LUA_REFNIL) return;
    State state(owner->Lock());
    loadFn.Push();
    state.PushString(text);
    state.Call(0);
    owner->Unlock();
}
} // namespace aw::lua
