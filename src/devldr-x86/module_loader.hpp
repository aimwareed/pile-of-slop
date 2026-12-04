#pragma once

#include <windows.h>

#include <mutex>
#include <string>
#include <vector>

namespace aw::ui { class CommandContext; }

namespace devldr {

enum class InjectionMethod : int {
    Thread = 0,
    PeekMessageWSteam = 1,
    PeekMessageASteam = 2,
    PeekMessageWOrigin = 3,
    PeekMessageAOrigin = 4,
    VirtualFreeEac = 5,
    Instrumentation = 6,
    MapOnly = 7,
};

struct LoadRequest {
    std::wstring processName;
    std::wstring moduleName;
    DWORD processId = 0;
    InjectionMethod method = InjectionMethod::Thread;
    bool debugMode = false;
    bool exitAfterLoad = false;
    bool mapSyscalls = false;
};

class ModuleLoader {
public:
    ModuleLoader() = default;
    ~ModuleLoader();
    ModuleLoader(const ModuleLoader&) = delete;
    ModuleLoader& operator=(const ModuleLoader&) = delete;

    // 0x40F020. The argument vector includes the command name at index zero.
    void Submit(const std::vector<std::string>& arguments);
    bool Busy();

private:
    static DWORD WINAPI ThreadEntry(void* parameter);
    static bool Run(LoadRequest& request);

    std::mutex mutex;
    HANDLE worker = nullptr;
};

// 0x40F680 registers "loadmodule" and supplies its fixed help text.
void RegisterLoadModuleCommand(aw::ui::CommandContext& commands, ModuleLoader& loader);

} // namespace devldr
