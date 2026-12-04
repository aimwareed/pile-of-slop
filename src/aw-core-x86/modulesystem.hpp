#pragma once

#include "callbackmgrbase.hpp"
#include "modulemgrbase.hpp"

namespace aw {

class ModuleSystem : public ModuleMgr, public CallbackMgrBase {
public:
    ~ModuleSystem();
    void Init(void (*setupFn)(ModuleSystem*));
    void ReleaseModules();
    int GetInitThreadId() const { return m_initThreadId; }

protected:
    void ModuleHook();
    void ModuleInit(void (*setupFn)(ModuleSystem*));
    void PostInit();
    void PreInit();
    void WaitForCallbacks();
    static void StaticInit();

    bool m_inInit = false;
    bool m_initialized = false;
    int m_initThreadId = -1;
};

ModuleSystem* GetModuleSystem();

template <typename T, typename TTyped>
ModuleBaseImpl<T, TTyped>::ModuleBaseImpl(ModuleMgrBase& manager) : mgr(&manager) {
    manager.RegisterModuleInternal(TTyped::StaticId(), this);
}

template <typename T>
class Module : public ModuleBaseImpl<T, TypedObject<T, ModuleBase>> {
protected:
    Module() : ModuleBaseImpl<T, TypedObject<T, ModuleBase>>(*GetModuleSystem()) {}
};

template <typename T>
ModuleWithFactory<T>::ModuleWithFactory()
    : ModuleBaseImpl<T, TypedObject<T, ModuleBase>>(*GetModuleSystem()) {}

} // namespace aw
