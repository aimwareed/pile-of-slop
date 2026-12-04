#pragma once
#include "state.hpp"

namespace aw::lua {
class Context;
struct LoadScript;
struct UnloadScript;
struct IsScriptRunning;

class LibraryBase {
public:
    using CFunction = int (*)(lua_State*);
    virtual ~LibraryBase() = default;
    virtual void Init(Context* owner);
    virtual void OnLoadScript(LoadScript&) {}
    virtual void OnUnloadScript(UnloadScript&) {}
    virtual void OnIsScriptRunning(IsScriptRunning&) {}
    void AddCFunction(const char* name, CFunction function);
    void BeginTable(const char* name);
    void EndTable();
protected:
    Context* context = nullptr;
    lua_State* lua = nullptr;
    std::string tableName;
    bool newTable = false;
};

template<class T> class Library : public LibraryBase {
public:
    static T* GetInstance() { return instance; }
    template<void (T::*method)(State&)> static int BindThunk(lua_State* lua) {
        State state(lua);
        (instance->*method)(state);
        return state.GetRetCount();
    }
protected:
    Library() { instance = static_cast<T*>(this); }
    ~Library() override { instance = nullptr; }
    static inline T* instance = nullptr;
};
} // namespace aw::lua
