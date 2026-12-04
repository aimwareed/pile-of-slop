#include "window_bridge.hpp"

#include "process_query.hpp"

#include "../aw-core-x86/string.hpp"

namespace devldr {

// 0x462610 stores the target process/window and sends three payload words with
// SendMessageTimeoutW(WM_COPYDATA-class message 0x4A).
bool ProcessWindowBridge::Bind(DWORD id) {
    processId = id;
    window = FindProcessWindow({id, {}, {}});
    return window != nullptr;
}

// 0x462670/0x462690 resolve a message receiver by process name.
bool ProcessWindowBridge::BindProcess(std::string_view processName) {
    ProcessSnapshot snapshot;
    const std::wstring wide = aw::UTF8ToUTF16(processName);
    const auto id = snapshot.FindId(wide);
    return id && Bind(*id);
}

LRESULT ProcessWindowBridge::Send(std::uintptr_t first,
                                  std::uintptr_t second,
                                  std::uintptr_t third) const {
    if (!window || !processId) {
        return 0;
    }
    const std::uintptr_t payload[] = {first, second, third};
    DWORD_PTR result = 0;
    return SendMessageTimeoutW(
               window, 0x4A,
               static_cast<WPARAM>(processId),
               reinterpret_cast<LPARAM>(payload),
               SMTO_ABORTIFHUNG | SMTO_BLOCK, 1000, &result)
               ? static_cast<LRESULT>(result)
               : 0;
}

} // namespace devldr
