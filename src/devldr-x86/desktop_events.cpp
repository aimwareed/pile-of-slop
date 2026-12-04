#include "desktop_events.hpp"

#include <chrono>
#include <system_error>
#include <utility>

namespace devldr {
namespace {

constexpr std::uint32_t desktopCommandEventId = 74;

bool ElapsedSecond() {
    static ULONGLONG previous = 0;
    const ULONGLONG now = GetTickCount64();
    if (previous != 0 && now - previous < 1000) {
        return false;
    }
    previous = now;
    return true;
}

} // namespace

bool ModuleFileWatcher::Poll(std::wstring_view candidate) {
    if (!ElapsedSecond()) {
        return changed;
    }

    if (path != candidate) {
        path.assign(candidate);
        initialized = false;
        changed = false;
    }
    if (path.empty()) {
        return false;
    }

    std::error_code error;
    const auto timestamp = std::filesystem::last_write_time(
        std::filesystem::path(path), error);
    if (error) {
        return changed;
    }
    if (!initialized) {
        lastWrite = timestamp;
        initialized = true;
        return false;
    }
    if (timestamp != lastWrite) {
        lastWrite = timestamp;
        changed = true;
    }
    return changed;
}

bool DispatchDesktopCommandEvent(DesktopCommandSink& sink,
                                 const DesktopCommandEvent& event) {
    return event.id == desktopCommandEventId &&
           sink.ExecuteDesktopCommand(event);
}

} // namespace devldr
