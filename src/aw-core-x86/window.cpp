#include "window.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cwchar>

namespace aw::nt {

namespace {

struct WindowEnumContext {
    DWORD processId = 0;
    const wchar_t* className = nullptr;
    const wchar_t* windowTitle = nullptr;
    HWND result = nullptr;
};

} // namespace

int __stdcall GetProcessWindowEnumCallback(HWND hwnd, long lParam) {
    auto* ctx = reinterpret_cast<WindowEnumContext*>(static_cast<LONG_PTR>(lParam));
    DWORD pid = 0;
    if (!GetWindowThreadProcessId(hwnd, &pid) || pid != ctx->processId) {
        return TRUE;
    }

    if (ctx->className) {
        wchar_t buf[1024]{};
        GetClassNameW(hwnd, buf, 1024);
        if (std::wcscmp(buf, ctx->className) != 0) {
            return TRUE;
        }
    }

    if (ctx->windowTitle) {
        wchar_t buf[1024]{};
        GetWindowTextW(hwnd, buf, 1024);
        if (std::wcscmp(buf, ctx->windowTitle) != 0) {
            return TRUE;
        }
    }

    ctx->result = hwnd;
    return FALSE;
}

HWND GetProcessWindow(int processId, const wchar_t* className, const wchar_t* windowTitle) {
    WindowEnumContext ctx{static_cast<DWORD>(processId), className, windowTitle, nullptr};
    return !EnumWindows(reinterpret_cast<WNDENUMPROC>(&GetProcessWindowEnumCallback), reinterpret_cast<LPARAM>(&ctx))
         ? ctx.result
         : nullptr;
}

bool GetWindowScreenSize(HWND hwnd, int& outWidth, int& outHeight) {
    RECT rc{};
    if (!GetClientRect(hwnd, &rc)) {
        return false;
    }
    const int w = rc.right - rc.left;
    const int h = rc.bottom - rc.top;
    if (IsIconic(hwnd) || w == 0 || h == 0) {
        return false;
    }
    outWidth = w;
    outHeight = h;
    return true;
}

} // namespace aw::nt
