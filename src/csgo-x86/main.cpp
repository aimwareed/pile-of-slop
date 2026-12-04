// Reconstructed entry point from csgo-x86:main.obj + csgo-x86.map
#include "../aw-core-x86/modulesystem.hpp"

#include "../aw-core-x86/crashhandler.hpp"

#include <windows.h>

namespace aw {
namespace csgo {

namespace sdk { void RegisterModules(ModuleMgr* manager); }
namespace mod { void RegisterCommonModules(ModuleMgr* manager); void RegisterModules(ModuleMgr* manager); }
namespace hk  { void RegisterModules(ModuleMgr* manager); }

void CheatSetup(ModuleSystem* sys) {
    mod::RegisterCommonModules(sys);
    sdk::RegisterModules(sys);
    mod::RegisterModules(sys);
    hk::RegisterModules(sys);
}

void CheatThreadMain() {
    auto* crashHandler = new CrashHandlerPublic();
    CrashHandler::Init(crashHandler);

    if (ModuleSystem* modSys = GetModuleSystem()) {
        modSys->Init(&CheatSetup);
    }
}

} // namespace csgo
} // namespace aw

DWORD WINAPI PanicThread(LPVOID lpParameter)
{
    static bool exit = false;
	// don't let proceed unload until user press specified key
	while (!exit)
		::Sleep(500UL);

	// call detach code and exit this thread
	::FreeLibraryAndExitThread(static_cast<HMODULE>(lpParameter), EXIT_SUCCESS);
}

// BOOL APIENTRY aw_csgo_threadmain(HMODULE, DWORD, LPVOID) {
//     aw::csgo::CheatThreadMain();
// }
BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID) {
    if (dwReason == DLL_PROCESS_ATTACH) {
        // create panic thread, it isn't critical error if it fails
        const HANDLE hThread = ::CreateThread(nullptr, 0U, &PanicThread, hModule, 0UL, nullptr);
		if (hThread != nullptr)
			::CloseHandle(hThread);
        aw::csgo::CheatThreadMain();
    }
    return TRUE;
}
