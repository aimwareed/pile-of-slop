#pragma once

#include <windows.h>

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "../aw-core-x86/typedobject.hpp"

namespace devldr {

// 0x40EC20 samples the selected module file once per second. A timestamp
// change is latched and forwarded to the desktop callback object.
class ModuleFileWatcher {
public:
    bool Poll(std::wstring_view path);
    bool Pending() const { return changed; }
    void Clear() { changed = false; }

private:
    std::wstring path;
    std::filesystem::file_time_type lastWrite{};
    bool initialized = false;
    bool changed = false;
};

struct DesktopCommandEvent
    : aw::TypedObject<DesktopCommandEvent, aw::CallbackVars> {
    std::uint32_t id = 0;
    std::uintptr_t first = 0;
    std::uintptr_t second = 0;
    std::uintptr_t third = 0;
};

class DesktopCommandSink {
public:
    virtual ~DesktopCommandSink() = default;
    virtual bool ExecuteDesktopCommand(const DesktopCommandEvent& event) = 0;
};

// 0x40F780 accepts a typed callback event, filters command ID 74 and invokes
// the desktop command object with the event's three payload words.
bool DispatchDesktopCommandEvent(DesktopCommandSink& sink,
                                 const DesktopCommandEvent& event);

} // namespace devldr
