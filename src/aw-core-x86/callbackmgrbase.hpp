#pragma once

#include "typedobject.hpp"

#include <vector>

namespace aw {

enum class CallbackFlags : int {
    None = 0,
    Default = 1
};

class CallbackEntry {
public:
    using FnPtr = void (CallbackObject::*)(CallbackVars&);

    CallbackObject* obj = nullptr;
    FnPtr fn = nullptr;
    int priority = 0;
    CallbackFlags flags = CallbackFlags::None;

    bool operator<(const CallbackEntry& other) const {
        return priority < other.priority;
    }
};

class CallbackMgrBase {
public:
    void RegisterCallbackInternal(
        CallbackObject* obj,
        unsigned int eventId,
        int priority,
        CallbackFlags flags,
        CallbackEntry::FnPtr fn);

    template <typename TEvent, typename TObj>
    void RegisterCallback(TObj* obj, int priority, CallbackFlags flags, void (TObj::*fn)(TEvent&)) {
        RegisterCallbackInternal(
            reinterpret_cast<CallbackObject*>(obj),
            TypedObject<TEvent, CallbackVars>::StaticId(),
            priority,
            flags,
            reinterpret_cast<CallbackEntry::FnPtr>(fn));
    }

    void RunCallbacks(CallbackVars& vars);
    void SortCallbacks();

private:
    std::vector<std::vector<CallbackEntry>> m_callbacks;
};

} // namespace aw
