#include "modulesystem.hpp"
#include "perftimer.hpp"
#include "thread.hpp"
#include "../aw-crt-x86/crtinit.hpp"

#include <chrono>
#include <thread>

namespace aw {

ModuleSystem* GetModuleSystem() {
    static ModuleSystem global;
    return &global;
}

// 0x476100 waits for in-flight initialization callbacks, bounded to two
// seconds, before the module and callback storage is destroyed.
void ModuleSystem::WaitForCallbacks() {
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::seconds(2);
    while (m_inInit && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
    }
}

// Global teardown at 0x4761A0. Explicit shutdown is normally performed by
// RunDesktopMessageLoop; this destructor keeps the same teardown valid for
// tests and non-desktop hosts.
ModuleSystem::~ModuleSystem() {
    if (!m_modules.empty()) {
        WaitForCallbacks();
        ReleaseModules();
    }
    // 0x476180 marks the singleton as destructed.
    m_inInit = false;
    m_initialized = true;
    m_initThreadId = -1;
}

void ModuleSystem::Init(void (*setupFn)(ModuleSystem*)) {
    if (this == GetModuleSystem()) {
        StaticInit();
    }

    // m_modules.clear();
    m_inInit = false;
    m_initThreadId = -1;

    PreInit();
    if (setupFn) {
        ModuleInit(setupFn);
        ModuleHook();
    }
    PostInit();
}

// Storage cleanup at devldr 0x4761C9 and 0x4761D0, after the shutdown callbacks.
void ModuleSystem::ReleaseModules() {
    ReleaseCallbacks();
    // 0x461AC0 destroys modules in descending slot order.
    for (auto it = m_modules.rbegin(); it != m_modules.rend(); ++it)
        it->reset();
    decltype(m_modules){}.swap(m_modules);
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
