#include "sdk.hpp"

namespace aw::csgo::sdk {
ProcessModuleInfo clientdll, serverdll, enginedll;

void SDKInitializer::InitModules() {
    clientdll.Init(0xc9f4e76b, true, true);
    serverdll.Init(0xd0997e95, true, true);
    enginedll.Init(0x65b679de, true, true);
}
}
