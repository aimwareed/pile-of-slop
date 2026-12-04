#pragma once

struct lua_State;

extern "C" {
const void* lj_get_metatable(lua_State* state, int index);
void* lj_get_userdata(lua_State* state, int index, const void* expectedMetatable);
}
