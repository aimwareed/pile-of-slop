// Reconstructed entry point from csgo-x86:main.obj + csgo-x86.map
#include "../aw-core-x86/modulesystem.hpp"

#include "../aw-core-x86/crashhandler.hpp"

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

extern "C" int __stdcall aw_csgo_threadmain(void* /*reserved*/) {
    aw::csgo::CheatThreadMain();
    return 0;
}
