#pragma once

#include "inputbase.hpp"

struct HWND__;
using HWND = HWND__*;

namespace aw::hk {

struct Win32Msg : public TypedObject<Win32Msg, CallbackVars> {
    HWND hwnd = nullptr;
    unsigned int msg = 0;
    unsigned int wParam = 0;
    long lParam = 0;
    long result = 0;
    bool passToOriginal = true;
};

class Win32Input : public InputBase {
public:
    Win32Input();
    static long __stdcall HkWindowProc(HWND hwnd, unsigned int msg, unsigned int wParam, long lParam);

    void OnHook(CommonHook& hook);
    void OnMsg(Win32Msg& msg);
    void OnUnhook(CommonUnhook& unhook);
    bool ProcessInputMsg(unsigned int msg, unsigned int wParam, long lParam);
    void SetWindowHandle(HWND hwnd) { m_hwnd = hwnd; }
    void UpdateMousePos() override;

protected:
    bool IsKeyReleased(unsigned int msg);

    long(__stdcall* m_origWndProc)(HWND, unsigned int, unsigned int, long) = nullptr;
    HWND m_hwnd = nullptr;
    bool m_useRawInput = false;
};

} // namespace aw::hk
