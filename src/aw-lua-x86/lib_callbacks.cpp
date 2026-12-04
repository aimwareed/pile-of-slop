#include "lib_callbacks.hpp"
#include "context.hpp"
#include "lib_draw.hpp"
#include <algorithm>
#include <lua.hpp>

namespace aw::lua {
void LibCallbacks::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("callbacks");
    AddCFunction("Register", BindThunk<&LibCallbacks::Register>);
    AddCFunction("Unregister", BindThunk<&LibCallbacks::Unregister>);
    EndTable();
}

void LibCallbacks::Register(State& state) {
    const int count = state.GetArgCount();
    if (count < 2) return;
    std::string event(state.GetString(1));
    Reference function(lua, count == 2 ? 2 : 3);
    std::string id;
    if (count == 2) id = std::string(state.GetScriptName()) + "-callback-" + std::to_string(function.RegistryIndex());
    else id = state.GetString(2);
    additions.push_back({std::move(id), std::move(event), std::move(function)});
}

void LibCallbacks::Unregister(State& state) {
    if (state.GetArgCount() != 2) return;
    std::string event(state.GetString(1));
    removals.push_back({std::string(state.GetString(2)), std::move(event)});
}

unsigned int LibCallbacks::GetCallbackCount(const std::string& event) {
    auto found = callbacks.find(event);
    return found == callbacks.end() ? 0 : found->second.size();
}

void LibCallbacks::ProcessRegisterQueue() {
    if (dispatchDepth != 0) return;
    for (auto& item : additions) {
        callbacks[item.event].push_back({item.id, item.function});
    }
    additions.clear();
    for (const auto& item : removals) {
        auto found = callbacks.find(item.event);
        if (found != callbacks.end()) {
            std::erase_if(found->second, [&](const CallbackData& entry) { return entry.id == item.id; });
        }
    }
    removals.clear();
}

void LibCallbacks::RunCallback(CallbackData& callback, int args, const std::string& event) {
    callback.function.Push();
    for (int i = 1; i <= args; ++i) lua_pushvalue(lua, i);
    if (event == "Draw") LibDraw::GetInstance()->ResetDrawState();
    const int error = lua_pcall(lua, args, 0, 0);
    if (error) context->HandleError(error);
}

void LibCallbacks::RunInternal(const std::string& event) {
    ++dispatchDepth;
    if (auto found = callbacks.find(event); found != callbacks.end()) {
        const int args = lua_gettop(lua);
        for (auto& entry : found->second) RunCallback(entry, args, event);
    }
    --dispatchDepth;
    ProcessRegisterQueue();
}

void LibCallbacks::OnLoadScript(LoadScript&) { ProcessRegisterQueue(); }
void LibCallbacks::OnIsScriptRunning(IsScriptRunning& event) {
    for (auto& [name, entries] : callbacks) {
        for (auto& entry : entries) {
            if (entry.function.IsOwned(event.name)) event.running = true;
        }
    }
}
void LibCallbacks::OnUnloadScript(UnloadScript& event) {
    ++dispatchDepth;
    for (auto& [name, entries] : callbacks) {
        for (auto& entry : entries) {
            if (!entry.function.IsOwned(event.name)) continue;
            if (name == "Unload") RunCallback(entry, 0, name);
            removals.push_back({entry.id, name});
        }
    }
    --dispatchDepth;
}
} // namespace aw::lua
