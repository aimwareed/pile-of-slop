#include "win32input.hpp"
#include "../aw-core-x86/modulesystem.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <climits>

namespace aw::hk {

Win32Input::Win32Input() {
    auto* system = GetModuleSystem();
    mgr = system;
    system->RegisterModuleInternal(TypedObject<InputBase, ModuleBase>::StaticId(), this);
    system->RegisterCallback(static_cast<InputBase*>(this), 0, CallbackFlags::Default, &InputBase::OnInit);
    system->RegisterCallback(static_cast<InputBase*>(this), INT_MIN, CallbackFlags::Default, &InputBase::OnRenderStart);
    system->RegisterCallback(static_cast<InputBase*>(this), INT_MAX, CallbackFlags::Default, &InputBase::OnRenderFinish);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Win32Input::OnHook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Win32Input::OnUnhook);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &Win32Input::OnMsg);
}

long __stdcall Win32Input::HkWindowProc(HWND hwnd, unsigned int msg, unsigned int wParam, long lParam) {
    Win32Msg ev;
    ev.hwnd = hwnd;
    ev.msg = msg;
    ev.wParam = wParam;
    ev.lParam = lParam;
    ev.result = 0;
    ev.passToOriginal = true;

    GetModuleSystem()->RunCallbacks(ev);
    return ev.result;
}

bool Win32Input::IsKeyReleased(unsigned int msg) {
    return msg == WM_KEYUP
        || msg == WM_SYSKEYUP
        || msg == WM_LBUTTONUP
        || msg == WM_RBUTTONUP
        || msg == WM_MBUTTONUP
        || msg == WM_XBUTTONUP
        || msg == WM_NCLBUTTONUP
        || msg == WM_NCRBUTTONUP
        || msg == WM_NCMBUTTONUP
        || msg == WM_NCXBUTTONUP;
}

void Win32Input::OnHook(CommonHook&) {
    m_origWndProc = reinterpret_cast<decltype(m_origWndProc)>(
        SetWindowLongW(m_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Win32Input::HkWindowProc)));
}

void Win32Input::OnMsg(Win32Msg& msg) {
    const bool handled = ProcessInputMsg(msg.msg, msg.wParam, msg.lParam);
    if (!handled || !ShouldBlockInput() || IsKeyReleased(msg.msg) ||
        ((msg.msg == WM_KEYDOWN || msg.msg == WM_SYSKEYDOWN) && m_uiContext && !m_uiContext->HasTextInputFocus())) {
        if (msg.passToOriginal && m_origWndProc) {
            msg.result = CallWindowProcW(
                reinterpret_cast<WNDPROC>(m_origWndProc),
                msg.hwnd,
                msg.msg,
                msg.wParam,
                msg.lParam);
        }
    } else {
        msg.result = 0;
    }
}

void Win32Input::OnUnhook(CommonUnhook&) {
    SetWindowLongW(m_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(m_origWndProc));
}

bool Win32Input::ProcessInputMsg(unsigned int msg, unsigned int wParam, long lParam) {
    if (GetForegroundWindow() != m_hwnd && !IsKeyReleased(msg)) {
        return false;
    }

    switch (msg) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            HandleButtonPressed(Button::Mouse1, msg == WM_LBUTTONDBLCLK);
            return true;
        case WM_LBUTTONUP:
        case WM_NCLBUTTONUP:
            HandleButtonReleased(Button::Mouse1);
            return msg == WM_LBUTTONUP;
        case WM_RBUTTONDOWN:
        case WM_RBUTTONDBLCLK:
            HandleButtonPressed(Button::Mouse2, msg == WM_RBUTTONDBLCLK);
            return true;
        case WM_RBUTTONUP:
        case WM_NCRBUTTONUP:
            HandleButtonReleased(Button::Mouse2);
            return msg == WM_RBUTTONUP;
        case WM_MBUTTONDOWN:
        case WM_MBUTTONDBLCLK:
            HandleButtonPressed(Button::Mouse3, msg == WM_MBUTTONDBLCLK);
            return true;
        case WM_MBUTTONUP:
        case WM_NCMBUTTONUP:
            HandleButtonReleased(Button::Mouse3);
            return msg == WM_MBUTTONUP;
        case WM_XBUTTONDOWN:
        case WM_XBUTTONDBLCLK: {
            const WORD xb = HIWORD(wParam);
            if (xb == XBUTTON1) HandleButtonPressed(Button::Mouse4, msg == WM_XBUTTONDBLCLK);
            else if (xb == XBUTTON2) HandleButtonPressed(Button::Mouse5, msg == WM_XBUTTONDBLCLK);
            return true;
        }
        case WM_XBUTTONUP:
        case WM_NCXBUTTONUP: {
            const WORD xb = HIWORD(wParam);
            if (xb == XBUTTON1) HandleButtonReleased(Button::Mouse4);
            else if (xb == XBUTTON2) HandleButtonReleased(Button::Mouse5);
            return msg == WM_XBUTTONUP;
        }
        case WM_MOUSEWHEEL: {
            const short delta = static_cast<short>(HIWORD(wParam));
            m_scrollDelta += static_cast<float>(delta) * (1.0f / 120.0f);
            HandleButtonPressed(delta <= 0 ? Button::MouseWheelDown : Button::MouseWheelUp, false);
            return true;
        }
        case WM_MOUSEMOVE:
        case WM_SYSCHAR:
            return true;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN: {
            const bool repeat = (static_cast<unsigned int>(lParam) & 0x40000000u) != 0;
            if (!repeat || wParam == VK_LEFT || wParam == VK_RIGHT || wParam == VK_UP || wParam == VK_DOWN) {
                HandleButtonPressed(static_cast<Button>(wParam), false);
            }
            return true;
        }
        case WM_KEYUP:
        case WM_SYSKEYUP:
            HandleButtonReleased(static_cast<Button>(wParam));
            return true;
        case WM_CHAR:
            HandleCharInput(static_cast<char32_t>(wParam));
            return true;
        case WM_INPUT: {
            UINT size = sizeof(RAWINPUT);
            RAWINPUT raw{};
            if (m_useRawInput &&
                GetRawInputData(reinterpret_cast<HRAWINPUT>(static_cast<LONG_PTR>(lParam)), RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != static_cast<UINT>(-1) &&
                raw.header.dwType == RIM_TYPEMOUSE) {
                const USHORT flags = raw.data.mouse.usButtonFlags;
                if (flags & RI_MOUSE_LEFT_BUTTON_DOWN) HandleButtonPressed(Button::Mouse1, false);
                if (flags & RI_MOUSE_LEFT_BUTTON_UP) HandleButtonReleased(Button::Mouse1);
                if (flags & RI_MOUSE_RIGHT_BUTTON_DOWN) HandleButtonPressed(Button::Mouse2, false);
                if (flags & RI_MOUSE_RIGHT_BUTTON_UP) HandleButtonReleased(Button::Mouse2);
                if (flags & RI_MOUSE_MIDDLE_BUTTON_DOWN) HandleButtonPressed(Button::Mouse3, false);
                if (flags & RI_MOUSE_MIDDLE_BUTTON_UP) HandleButtonReleased(Button::Mouse3);
                if (flags & RI_MOUSE_BUTTON_4_DOWN) HandleButtonPressed(Button::Mouse4, false);
                if (flags & RI_MOUSE_BUTTON_4_UP) HandleButtonReleased(Button::Mouse4);
                if (flags & RI_MOUSE_BUTTON_5_DOWN) HandleButtonPressed(Button::Mouse5, false);
                if (flags & RI_MOUSE_BUTTON_5_UP) HandleButtonReleased(Button::Mouse5);
            }
            return true;
        }
        default:
            return false;
    }
}

void Win32Input::UpdateMousePos() {
    POINT pt{};
    GetCursorPos(&pt);
    ScreenToClient(m_hwnd, &pt);
    m_mouseX = pt.x;
    m_mouseY = pt.y;
}

} // namespace aw::hk
