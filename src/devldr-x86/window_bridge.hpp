#pragma once

#include <windows.h>

#include <cstdint>
#include <string_view>

namespace devldr {

// WM_COPYDATA-style desktop bridge reconstructed from 0x462610, 0x462670 and
// 0x462690. The three payload words are delivered to message 0x4A.
class ProcessWindowBridge {
public:
    bool Bind(DWORD processId);
    bool BindProcess(std::string_view processName);
    LRESULT Send(std::uintptr_t first, std::uintptr_t second = 0,
                 std::uintptr_t third = 0) const;

    HWND Window() const { return window; }
    DWORD ProcessId() const { return processId; }

private:
    HWND window = nullptr;
    DWORD processId = 0;
};

} // namespace devldr
