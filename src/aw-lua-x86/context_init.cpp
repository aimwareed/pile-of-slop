#include "cls_socket.hpp"
#include "context.hpp"
#include "cls_eulerangles.hpp"
#include "cls_file.hpp"
#include "cls_font.hpp"
#include "cls_guiobject.hpp"
#include "cls_texture.hpp"
#include "cls_vector3.hpp"
#include "lib_callbacks.hpp"
#include "lib_common.hpp"
#include "lib_draw.hpp"
#include "lib_file.hpp"
#include "lib_global.hpp"
#include "lib_gui.hpp"
#include "lib_http.hpp"
#include "lib_input.hpp"
#include "lib_mem.hpp"
#include "lib_network.hpp"
#include "lib_vector.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/thread.hpp"
#include <lua.hpp>

namespace aw::lua {
void Context::InitState() {
    state = luaL_newstate();
    auto open = [this](lua_CFunction function, const char* name) {
        lua_pushcfunction(state, function);
        lua_pushstring(state, name);
        lua_pcall(state, 1, 0, 0);
    };
    open(luaopen_base, "");
    open(luaopen_table, LUA_TABLIBNAME);
    open(luaopen_string, LUA_STRLIBNAME);
    open(luaopen_math, LUA_MATHLIBNAME);
    open(luaopen_debug, LUA_DBLIBNAME);
    open(luaopen_bit, LUA_BITLIBNAME);
    if (permissions.ffi) {
        luaopen_ffi(state);
        lua_setglobal(state, "ffi");
        lua_settop(state, 0);
    }

    RegisterLibrary<LibGlobal>();
    RegisterLibrary<LibCallbacks>();
    RegisterLibrary<LibDraw>();
    RegisterLibrary<LibCommon>();
    RegisterLibrary<LibInput>();
    RegisterLibrary<LibFile>();
    RegisterLibrary<LibVector>();
    RegisterLibrary<LibHttp>();
    RegisterLibraryBase(std::make_unique<LibNetwork>(GetDefaultWinsockImports()));
    RegisterLibrary<LibGui>();
    RegisterLibrary<LibMem>();
    RegisterClass<ClsFile>();
    RegisterClass<ClsFont>();
    RegisterClass<ClsTexture>();
    RegisterClass<ClsVector3>();
    RegisterClass<ClsEulerAngles>();
    RegisterClassBase(std::make_unique<ClsSocket>(GetDefaultWinsockImports()));
    RegisterClass<ClsGuiObject>();

    auto* system = static_cast<ModuleSystem*>(mgr);
    RegisterAPI event;
    event.context = this;
    event.state = state;
    system->RunCallbacks(event);
    for (auto& library : libraries) library->Init(this);
    for (auto& cls : classes) {
        cls->Init(this);
        cls->Commit();
    }
    api.clear();
    apiStrings.clear();
    lua_getglobal(state, "_G");
    CacheAPITable("_G");
    lua_pop(state, 1);
    if (system->GetInitThreadId() == ThreadCurrentId()) autorunPending = true;
    else RunFile("autorun.lua");
}
} // namespace aw::lua
