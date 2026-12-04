#include "context.hpp"
#include "lib_callbacks.hpp"
#include "lib_draw.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/string.hpp"
#include <cstring>
#include <lua.hpp>

namespace aw::lua {
std::string_view Context::CacheAPIString(const char* text, unsigned int size) {
    auto copy = std::make_unique<char[]>(size + 1);
    std::memcpy(copy.get(), text, size);
    std::string_view stored(copy.get(), size);
    apiStrings.push_back(std::move(copy));
    return stored;
}

void Context::CacheAPITable(const char* name) {
    std::unordered_set<const void*> visiting;
    auto visit = [&](auto&& self, const char* tableName) -> void {
        const auto* table = lua_topointer(state, -1);
        if (!visiting.insert(table).second) return;
        const auto key = CacheAPIString(tableName, std::strlen(tableName));
        lua_pushnil(state);
        while (lua_next(state, -2)) {
            // lua_tolstring can convert a numeric key in place. Keep the iteration key intact.
            lua_pushvalue(state, -2);
            std::size_t length = 0;
            const char* member = lua_tolstring(state, -1, &length);
            lua_pop(state, 1);
            if (member && lua_isfunction(state, -1)) api[key].insert(CacheAPIString(member, length));
            else if (member && lua_istable(state, -1) && std::strcmp(member, "_G") != 0) self(self, member);
            lua_pop(state, 1);
        }
        visiting.erase(table);
    };
    visit(visit, name);
}

void Context::RunScript(std::string_view script, std::string_view name) {
    UnloadScript unload;
    unload.name = name;
    auto* system = static_cast<ModuleSystem*>(mgr);
    system->RunCallbacks(unload);
    std::string chunk = "@";
    chunk += name;
    lua_settop(state, 0);
    int error = luaL_loadbufferx(state, script.data(), script.size(), chunk.c_str(), "bt");
    if (!error) error = lua_pcall(state, 0, LUA_MULTRET, 0);
    if (error) {
        HandleError(error);
        system->RunCallbacks(unload);
    } else {
        LoadScript load;
        load.name = name;
        system->RunCallbacks(load);
    }
    lua_settop(state, 0);
}

void Context::RunFile(std::string_view name) {
    const auto dot = name.rfind('.');
    if (dot == name.npos || name.substr(dot, 4) != ".lua") return;
    auto file = DiskFile::Open(UTF8ToUTF16(name), DiskFile::OpenMode::Read);
    if (!file) return;
    const auto script = file.ReadAsString();
    if (!script.empty()) {
        MutexLock lock(mutex);
        RunScript(script, name);
    }
}

void Context::OnFrame(aw::gfx::RenderFrame&) {
    if (autorunPending) {
        autorunPending = false;
        RunFile("autorun.lua");
    }
    LibDraw::GetInstance()->ResetDrawState();
    MutexLock lock(mutex);
    LibCallbacks::GetInstance()->RunInternal("Draw");
}
} // namespace aw::lua
