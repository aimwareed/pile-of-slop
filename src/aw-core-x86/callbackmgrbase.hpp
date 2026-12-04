#pragma once

#include "typedobject.hpp"

#include <cstring>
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
        CallbackEntry::FnPtr fnPtr = nullptr;
        auto rawObj = reinterpret_cast<std::uintptr_t>(obj);
#if defined(_MSC_VER) && defined(_M_IX86)
        static_assert(sizeof(fn) >= sizeof(fnPtr));
        static_assert(sizeof(fn) <= 2 * sizeof(std::uintptr_t),
                      "Virtual-inheritance member pointers are not supported by CallbackEntry::FnPtr");
        std::memcpy(&fnPtr, &fn, sizeof(fnPtr));
        if constexpr (sizeof(fn) == 2 * sizeof(std::uintptr_t)) {
            std::uintptr_t adj = 0;
            std::memcpy(&adj, reinterpret_cast<const char*>(&fn) + sizeof(fnPtr), sizeof(adj));
            rawObj += adj;
        }
#else
        fnPtr = reinterpret_cast<CallbackEntry::FnPtr>(fn);
#endif
        RegisterCallbackInternal(
            reinterpret_cast<CallbackObject*>(rawObj),
            TypedObject<TEvent, CallbackVars>::StaticId(),
            priority,
            flags,
            fnPtr);
    }

    void RunCallbacks(CallbackVars& vars);
    void SortCallbacks();

protected:
    void ReleaseCallbacks();

private:
    std::vector<std::vector<CallbackEntry>> m_callbacks;
};

} // namespace aw
