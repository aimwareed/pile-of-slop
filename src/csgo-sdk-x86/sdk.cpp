#include "sdk.hpp"

namespace aw::csgo::sdk {
void RegisterModules(ModuleMgr* manager) {
    manager->RegisterModule<SDKInitializer>();
}
SDKInitializer::SDKInitializer() {
    GetModuleSystem()->RegisterCallback(this, -10000, CallbackFlags::Default, &SDKInitializer::OnInit);
}
void SDKInitializer::OnInit(CommonInit&) {
    InitModules();
    InitInterfaces();
    InitPointers();
    InitConVars();
}
}
