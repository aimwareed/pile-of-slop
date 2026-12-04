#pragma once
#include "../aw-core-x86/mutex.hpp"
#include "../aw-core-x86/typedobject.hpp"
#include <string>
#include <memory>
#include <new>
#include <vector>
#include <string_view>
#include <unordered_map>
#include <unordered_set>

struct lua_State;
namespace aw::ui { struct XMLOverrideCreator; struct RegisterCommands; struct ConfigSave; struct SettingsNavTabs; struct SettingsAdvancedTab; }
namespace aw::gfx { struct RenderFrame; }
namespace aw::lua::ui { class LuaEditor; class LuaScriptsTab; class LuaSecurityGroup; }
namespace aw::lua {
class Context;
class LibraryBase;
class ClassBase;
struct RegisterAPI : aw::TypedObject<RegisterAPI, aw::CallbackVars> {
    Context* context;
    lua_State* state;
};
struct ScriptPerms {
    bool editLua = true, editConfig = true, internet = true, gameScript = true, ffi = false;
};
struct LoadScript : aw::TypedObject<LoadScript, aw::CallbackVars> { std::string_view name; };
struct UnloadScript : aw::TypedObject<UnloadScript, aw::CallbackVars> { std::string_view name; };
struct IsScriptRunning : aw::TypedObject<IsScriptRunning, aw::CallbackVars> {
    std::string_view name;
    bool running = false;
};

class Context : public aw::ModuleBaseImpl<Context, aw::TypedObject<Context, aw::ModuleBase>> {
public:
    Context();
    ~Context() override;
    lua_State* Lock();
    void Unlock();
    bool AllowsGameScript() const { return permissions.gameScript; }
    void RegisterLibraryBase(std::unique_ptr<LibraryBase> library);
    void RegisterClassBase(std::unique_ptr<ClassBase> cls);
    template<class T> void RegisterLibrary() {
        RegisterLibraryBase(std::unique_ptr<T>(new (std::nothrow) T()));
    }
    template<class T> void RegisterClass() {
        RegisterClassBase(std::unique_ptr<T>(new (std::nothrow) T()));
    }
    void OnInit(aw::CommonInit&);
    void OnShutdown(aw::CommonShutdown&);
    void OnRegisterCmds(aw::ui::RegisterCommands&);
    void OnConfigSave(aw::ui::ConfigSave&);
    void OnSettingsNavTabs(aw::ui::SettingsNavTabs&);
    void OnSettingsAdvancedTab(aw::ui::SettingsAdvancedTab&);
    void OnLoadScript(LoadScript& event);
    void OnUnloadScript(UnloadScript& event);
    void OnIsScriptRunning(IsScriptRunning& event);
    void OnXMLOverride(aw::ui::XMLOverrideCreator& event);
    void HandleError(int status);
    void RunFile(std::string_view name);
    void RunScript(std::string_view script, std::string_view name);
    void InitState();
    void ShutdownState();
    void ResetState();
    void OnFrame(aw::gfx::RenderFrame&);
    void Print(std::string_view message);
private:
    friend class LibraryBase;
    friend class ClassBase;
    friend class ui::LuaEditor;
    friend class ui::LuaSecurityGroup;
    friend class LibFile;
    friend class LibHttp;
    friend class LibNetwork;
protected:
    using Args = std::vector<std::string>;
    void RunCommand(Args& args);
    void LoadCommand(Args& args);
    void UnloadCommand(Args& args);
    void UnloadAllCommand(Args&);
    void ResetCommand(Args&);
private:
    std::string_view CacheAPIString(const char* text, unsigned int size);
    void CacheAPITable(const char* name);
    unsigned char fields8[12];
    lua_State* state = nullptr;
    aw::Mutex mutex;
    std::vector<std::unique_ptr<LibraryBase>> libraries;
    std::vector<std::unique_ptr<ClassBase>> classes;
    ScriptPerms permissions;
    std::unordered_map<std::string_view, std::unordered_set<std::string_view>> api;
    std::vector<std::unique_ptr<char[]>> apiStrings;
    bool autorunPending = false;
    ui::LuaScriptsTab* scriptsTab = nullptr;
    std::unique_ptr<ui::LuaSecurityGroup> securityGroup;
};
} // namespace aw::lua
