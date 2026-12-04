#include "lj_cutils.hpp"
#include <lua.hpp>

#ifdef AW_BUNDLED_LUAJIT
#include "lj_obj.h"

extern "C" TValue* index2adr(lua_State* state, int index);

static GCudata* getUserdataObject(lua_State* state, int index) {
    const TValue* value = index2adr(state, index);
    return tvisudata(value) ? reinterpret_cast<GCudata*>(gcval(value)) : nullptr;
}
static_assert(offsetof(GCudata, metatable) == 16 && sizeof(GCudata) == 24);
#endif

extern "C" const void* lj_get_metatable(lua_State* state, int index) {
#ifdef AW_BUNDLED_LUAJIT
    const GCudata* object = getUserdataObject(state, index);
    return object ? tabref(object->metatable) : nullptr;
#else
    if (lua_type(state, index) != LUA_TUSERDATA || !lua_getmetatable(state, index)) return nullptr;
    const void* metatable = lua_topointer(state, -1);
    lua_pop(state, 1);
    return metatable;
#endif
}

extern "C" void* lj_get_userdata(lua_State* state, int index, const void* expectedMetatable) {
#ifdef AW_BUNDLED_LUAJIT
    GCudata* object = getUserdataObject(state, index);
    if (!object || tabref(object->metatable) != expectedMetatable) return nullptr;
    return uddata(object);
#else
    if (lua_type(state, index) != LUA_TUSERDATA || lj_get_metatable(state, index) != expectedMetatable)
        return nullptr;
    return lua_touserdata(state, index);
#endif
}
