#include "gamewindow.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace aw::csgo::sdk {
HWND GetGameWindow() {
    static HWND window = [] {
        while (true) {
            if (auto hwnd = nt::GetProcessWindow(GetCurrentProcessId(), L"Valve001", nullptr)) return hwnd;
            Sleep(100);
        }
    }();
    return window;
}
}
