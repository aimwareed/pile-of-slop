#include "callbackmgrbase.hpp"

#include <algorithm>

namespace aw {

void CallbackMgrBase::RegisterCallbackInternal(
    CallbackObject* obj,
    unsigned int eventId,
    int priority,
    CallbackFlags flags,
    CallbackEntry::FnPtr fn) {
    if (eventId >= m_callbacks.size()) {
        m_callbacks.resize(eventId + 1);
    }
    m_callbacks[eventId].push_back(CallbackEntry{obj, fn, priority, flags});
}

void CallbackMgrBase::RunCallbacks(CallbackVars& vars) {
    const unsigned int id = vars.GetId();
    if (id == static_cast<unsigned int>(-1) || id >= m_callbacks.size()) {
        return;
    }
    for (const auto& entry : m_callbacks[id]) {
        (entry.obj->*entry.fn)(vars);
    }
}

void CallbackMgrBase::SortCallbacks() {
    for (auto& list : m_callbacks) {
        std::sort(list.begin(), list.end());
    }
}

// devldr 0x461C40
void CallbackMgrBase::ReleaseCallbacks() {
    decltype(m_callbacks){}.swap(m_callbacks);
}

} // namespace aw
