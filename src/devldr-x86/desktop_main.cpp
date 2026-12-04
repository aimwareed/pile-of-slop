#include "desktop_session.hpp"

#include <windows.h>

// 0x406A70 runs the application, then exits with status zero.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    devldr::RunDesktopSession();
    ExitProcess(0);
}
