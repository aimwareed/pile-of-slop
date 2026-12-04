#include "modulemgrbase.hpp"
#include "modulesystem.hpp"

namespace aw {

ModuleBase* ModuleMgrBase::FindModuleInternal(unsigned int id) {
    if (id >= m_modules.size()) {
        return nullptr;
    }
    return m_modules[id].get();
}

void ModuleMgrBase::RegisterModuleInternal(unsigned int id, ModuleBase* mod) {
    if (id >= m_modules.size()) {
        m_modules.resize(id + 1);
    }
    m_modules[id].reset(mod);
}

ModuleMgr* GetModuleMgr() {
    return reinterpret_cast<ModuleMgr*>(GetModuleSystem());
}

} // namespace aw
