#include "library.hpp"
#include "context.hpp"
#include <lua.hpp>

namespace aw::lua {
void LibraryBase::Init(Context* owner) {
    context = owner;
    lua = owner->state;
}
void LibraryBase::BeginTable(const char* name) {
    lua_getglobal(lua, name);
    newTable = !lua_istable(lua, -1);
    if (newTable) {
        lua_pop(lua, 1);
        lua_newtable(lua);
        tableName = name;
    }
}
void LibraryBase::AddCFunction(const char* name, CFunction function) {
    lua_pushstring(lua, name);
    lua_pushcfunction(lua, function);
    lua_settable(lua, -3);
}
void LibraryBase::EndTable() {
    if (newTable) {
        lua_setglobal(lua, tableName.c_str());
        tableName.clear();
    } else lua_pop(lua, 1);
}
} // namespace aw::lua
