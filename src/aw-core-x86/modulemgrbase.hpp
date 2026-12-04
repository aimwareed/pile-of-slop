#pragma once

#include "typedobject.hpp"
#include "errorhandler.hpp"

#include <memory>
#include <vector>

namespace aw {

class ModuleMgrBase {
public:
    ModuleBase* FindModuleInternal(unsigned int id);
    void RegisterModuleInternal(unsigned int id, ModuleBase* mod);

protected:
    std::vector<std::unique_ptr<ModuleBase>> m_modules;
};

class ModuleMgr : public ModuleMgrBase {
public:
    template <typename T>
    T* RegisterModule() {
        return FindOrCreateModule<T>();
    }

    template <typename T>
    T* FindModule(bool required = false) {
        auto* existing = static_cast<T*>(FindModuleInternal(T::__typedIndex));
        if (!existing && required) ErrorHandler("Generic");
        return existing;
    }

    template <typename T>
    T* CreateModule() {
        return ModuleWithFactory<T>::CreateModule();
    }

    template <typename T>
    T* FindOrCreateModule() {
        T* existing = FindModule<T>(false);
        if (!existing) {
            existing = CreateModule<T>();
        }
        return existing;
    }
};

ModuleMgr* GetModuleMgr();

} // namespace aw
