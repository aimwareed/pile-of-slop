#include "modulesystem.hpp"
#include "perftimer.hpp"
#include "thread.hpp"
#include "../aw-crt-x86/crtinit.hpp"

namespace aw {

ModuleSystem* GetModuleSystem() {
    static ModuleSystem global;
    return &global;
}

void ModuleSystem::Init(void (*setupFn)(ModuleSystem*)) {
    if (this == GetModuleSystem()) {
        StaticInit();
    }

    m_modules.clear();
    m_inInit = false;
    m_initThreadId = -1;

    PreInit();
    if (setupFn) {
        ModuleInit(setupFn);
        ModuleHook();
    }
    PostInit();
}

void ModuleSystem::ModuleHook() {
    CommonHook hook(this);
    RunCallbacks(hook);
    m_inInit = false;
}

void ModuleSystem::ModuleInit(void (*setupFn)(ModuleSystem*)) {
    m_inInit = true;
    setupFn(this);
    SortCallbacks();
    CommonInit init(this);
    RunCallbacks(init);
}

void ModuleSystem::PostInit() {
    m_initialized = true;
    m_initThreadId = -1;
}

void ModuleSystem::PreInit() {
    m_initThreadId = ThreadCurrentId();
}

void ModuleSystem::StaticInit() {
    PerfTimer::StaticInit();
    crt::RunGlobalInitializers();
}

} // namespace aw
