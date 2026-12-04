#pragma once
namespace aw::csgo::ui { class WeaponGroupbox; class HitboxSelection; class SpectatorWindow; class MainWindow; }
namespace aw::lua { class LibGui; }
namespace aw::lua::ui { class LuaScriptsTab; }
namespace aw::lua::ui { class LuaEditor; }
namespace devldr { class DesktopControlPanel; class DesktopSession; class DesktopUi; }

#include "dpi.hpp"
#include "../aw-core-x86/mutex.hpp"
#include "../aw-core-x86/perftimer.hpp"
#include "../aw-core-x86/typedobject.hpp"

#include <fmt/core.h>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace aw::gfx { class RenderSystem; struct RenderFrame; }
namespace aw::hk { class InputBase; }

namespace aw::ui {
namespace component { class WindowSearch; class TextEdit; }
class Context;
class ObjectMgr;
struct DpiChanged : aw::TypedObject<DpiChanged, aw::CallbackVars> { int dpi; };
class Window;
struct WindowHeaderButton;
class VariableMgr;
class UtilCommands;
class BindSystem;
class AliasSystem;
class AdvancedTab;
class Resources;
class Console;
class ConCommand;
struct RegisterCommands;

class CommandContext : public aw::ModuleBaseImpl<CommandContext, aw::TypedObject<CommandContext, aw::ModuleBase>> {
public:
    CommandContext();
    ~CommandContext() override;
    using Arguments = std::vector<std::string>;
    static std::string ConnectArgs(const Arguments& args, unsigned int start);
    void Clear(Arguments& args);
    void KeysCommand(Arguments& args);
    void VarsCommand(Arguments& args);
    void CmdsCommand(Arguments& args);
    void FindStrCommand(Arguments& args);
    static const char* ParseCommand(const char* command, std::vector<std::string>& args);
    ConCommand* FindCommand(std::string_view name);
    ConCommand* RegisterCommand(std::string_view name, void (*callback)(void*, std::vector<std::string>&), void* arg);
    void ExecuteCommand(const char* command, int flags);
    void Printf(std::string_view message);
    template<class... Args> requires (sizeof...(Args) > 0)
    void Printf(fmt::format_string<Args...> format, Args&&... args) {
        Printf(fmt::vformat(format, fmt::make_format_args(args...)));
    }
private:
    friend class ConsoleInput;
    friend class UtilCommands;
    Context* context;
    hk::InputBase* input;
    std::vector<std::unique_ptr<ConCommand>> commands;
};

class Context : public aw::ModuleBaseImpl<Context, aw::TypedObject<Context, aw::ModuleBase>> {
public:
    Context();
    ~Context() override;
    void OnFrame(gfx::RenderFrame& frame);
    void OnInit(aw::CommonInit& init);
    void OnPostInit(aw::CommonInit& init);
    void OnRegisterCmds(RegisterCommands& event);
    void GuiAttributesCommand(CommandContext::Arguments& args);
    void GuiElementsCommand(CommandContext::Arguments& args);
    bool ShouldPreventGameInput();
    ObjectMgr* LockObjects();
    void UnlockObjects();
    void OnDpiChanged(DpiChanged& event);
    Console* GetConsole();
    bool IsActive();
    bool HasTextInputFocus() const { return preventInput; }
    gfx::RenderSystem* GetRenderSystem() const { return renderSystem; }
// private:
    friend class ::devldr::DesktopSession;
    friend class ::devldr::DesktopUi;
    friend class ::devldr::DesktopControlPanel;
    friend class FileBrowser;
    friend class aw::csgo::ui::WeaponGroupbox;
    friend class aw::csgo::ui::HitboxSelection;
    friend class aw::csgo::ui::SpectatorWindow;
    friend class aw::csgo::ui::MainWindow;
    friend class aw::lua::LibGui;
    friend class aw::lua::ui::LuaEditor;
    friend class SettingsTab;
    friend class AdvancedTab;
    friend class ConfigurationTab;
    friend class aw::lua::ui::LuaScriptsTab;
    friend class ActiveBinds;
    friend class ActiveBindsWindow;
    friend class VariableMgr;
    friend class BindSystem;
    friend class ConVar;
    friend class CommandContext;
    friend class MessageBox;
    friend class ConsoleLog;
    friend class ConsoleInput;
    friend class UtilCommands;
    friend class Console;
    friend class Resources;
    friend class XMLDocument;
    friend class ObjectBase;
    friend class Keybox;
    friend class Window;
    friend class component::WindowSearch;
    friend class component::TextEdit;
    friend WindowHeaderButton WindowExitButton(Window*, void (*)(Window*));
    // Names follow the module lookups in the constructor and the frame callback.
    aw::Mutex mutex;
    ObjectMgr* objectMgr;
    VariableMgr* variables;
    CommandContext* commands;
    UtilCommands* utilCommands;
    BindSystem* binds;
    AliasSystem* aliases;
    hk::InputBase* input;
    gfx::RenderSystem* renderSystem;
    Resources* resources;
    AdvancedTab* advancedTab;
    Console* console;
    Dpi dpi;
    aw::PerfTimer timer;
    float lastElapsedSeconds;
    bool preventInput;
    std::string config;
    bool loadConfig;
    unsigned char state105;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(Context) == 112 && sizeof(CommandContext) == 28);
#endif
} // namespace aw::ui
