#include "context.hpp"
#include "class.hpp"
#include "library.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/console.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include <lua.hpp>

namespace aw::lua {
lua_State* Context::Lock() {
    mutex.Lock(0);
    return state;
}
void Context::Unlock() { mutex.Unlock(); }
void Context::RegisterLibraryBase(std::unique_ptr<LibraryBase> library) { libraries.push_back(std::move(library)); }
void Context::RegisterClassBase(std::unique_ptr<ClassBase> cls) { classes.push_back(std::move(cls)); }

void Context::OnLoadScript(LoadScript& event) {
    for (auto& library : libraries) library->OnLoadScript(event);
}
void Context::OnUnloadScript(UnloadScript& event) {
    lua_gc(state, LUA_GCCOLLECT, 0);
    for (auto& library : libraries) library->OnUnloadScript(event);
    lua_gc(state, LUA_GCCOLLECT, 0);
    if (auto* objects = GetModuleMgr()->FindModule<aw::ui::ObjectMgr>()) objects->ProcessDeletionQueue();
}
void Context::HandleError(int) {
    if (const char* error = lua_tostring(state, -1)) Print(std::string(error) + '\n');
    if (lua_gettop(state) > 0) lua_pop(state, 1);
}
void Context::OnIsScriptRunning(IsScriptRunning& event) {
    for (auto& library : libraries) library->OnIsScriptRunning(event);
}
void Context::Print(std::string_view message) {
    if (auto* ui = GetModuleMgr()->FindModule<aw::ui::Context>()) {
        auto* objects = ui->LockObjects();
        if (objects && ui->GetConsole()) ui->GetConsole()->Printf(message);
        ui->UnlockObjects();
    }
}
} // namespace aw::lua
