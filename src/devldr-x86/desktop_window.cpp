#include "desktop_window.hpp"

#include <dwmapi.h>
#include <windowsx.h>

#include <utility>

#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/rsrc.hpp"
#include "../aw-gfx-x86/d3d9_resources.hpp"
#include "../aw-gfx-x86/d3d9_thread.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/win32input.hpp"
#include "../aw-ui-x86/context.hpp"

namespace devldr {

namespace {

#include "desktop_icon.inc"

// Resource descriptor at 0x4BF050.
aw::rsrc::Resource desktopIcon{desktopIconData, sizeof(desktopIconData), "png", 0xb0b6053d};

// 0x4145D0
SIZE DesktopSize() {
    RECT rect{};
    GetWindowRect(GetDesktopWindow(), &rect);
    return {rect.right, rect.bottom};
}

bool SupportsBorderlessFrame() {
    // The x86 image reads these version fields directly from the PEB.
    using GetVersion = LONG (WINAPI*)(OSVERSIONINFOW*);
    const auto query = reinterpret_cast<GetVersion>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
    OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    return query && query(&version) == 0 &&
        (version.dwMajorVersion > 6 ||
         (version.dwMajorVersion == 6 && version.dwMinorVersion > 1));
}

} // namespace

// Window manager construction in 0x405A00.
WindowList::WindowList() : renderer(*aw::GetModuleMgr()->FindOrCreateModule<aw::gfx::RenderSystem>()) {}

// 0x406390 releases the vector of owned windows.
WindowList::~WindowList() = default;

// 0x40EEF3 stores the window before calling its virtual Create at 0x40EF3B.
bool WindowList::Add(std::unique_ptr<DesktopWindow> window, const WindowOptions& options) {
    auto& added = *windows.emplace_back(std::move(window));
    if (added.Create(options))
        return true;

    windows.pop_back();
    return false;
}

// 0x414600
bool WindowList::Update() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    for (auto it = windows.begin(); it != windows.end();) {
        if (UpdateWindow(**it))
            ++it;
        else
            it = windows.erase(it);
    }
    return !windows.empty() && !stop.load();
}

// 0x4146F0
bool WindowList::UpdateWindow(DesktopWindow& window) {
    current = &window;
    return window.Update();
}

void WindowList::RequestStop() {
    stop.store(true);
}

void WindowList::Run() {
    while (!stop.load() && Update()) {
    }
}

// The desktop dispatch loop starts at 0x4067A0.
void RunDesktopMessageLoop(aw::ModuleSystem& modules) {
    if (auto* windows = modules.FindModule<WindowList>())
        windows->Run();

    // The teardown call at 0x4067CA dispatches unhook before shutdown.
    aw::CommonUnhook unhook(&modules);
    modules.RunCallbacks(unhook);
    aw::CommonShutdown shutdown;
    modules.RunCallbacks(shutdown);
    modules.ReleaseModules();
}

// 0x4134D0 requests shutdown through the window manager's atomic stop flag.
void RequestDesktopStop() {
    if (auto* windows = aw::GetModuleMgr()->FindModule<WindowList>(true))
        windows->RequestStop();
}

// 0x414710. The two wide strings use standard construction.
DesktopWindow::DesktopWindow(WindowList& owner) : owner(owner) {}

// The deleting destructor at 0x414910 destroys the HWND and releases the strings via 0x414780.
DesktopWindow::~DesktopWindow() {
    if (hwnd)
        DestroyWindow(hwnd);
}

// 0x414950. The string assignments incorporate the STL helper at 0x414800.
bool DesktopWindow::Create(const WindowOptions& requested) {
    options = requested;
    const DWORD style = options.borderless
        ? WS_POPUP : (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX);
    const DWORD exStyle = options.noRedirectionBitmap ? WS_EX_NOREDIRECTIONBITMAP : 0;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_DBLCLKS;
    windowClass.lpfnWndProc = &WindowProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_MENU + 1);
    windowClass.lpszClassName = options.className.c_str();
    RegisterClassExW(&windowClass);

    RECT rect{0, 0, options.width, options.height};
    AdjustWindowRectEx(&rect, style, FALSE, exStyle);
    const int width = rect.right - rect.left;
    const int height = rect.bottom - rect.top;
    const SIZE desktop = DesktopSize();
    CreateWindowExW(exStyle, windowClass.lpszClassName, options.title.c_str(), style,
                    desktop.cx / 2 - width / 2, desktop.cy / 2 - height / 2,
                    width, height, nullptr, nullptr, windowClass.hInstance, this);

    if (options.borderless && !options.noRedirectionBitmap && SupportsBorderlessFrame()) {
        const DWMNCRENDERINGPOLICY policy = DWMNCRP_ENABLED;
        const MARGINS margins{1, 1, 1, 1};
        DwmSetWindowAttribute(hwnd, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
        DwmExtendFrameIntoClientArea(hwnd, &margins);
    }
    return true;
}

// 0x414B50
LRESULT DesktopWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_DESTROY:
    case WM_CLOSE:
    case WM_QUIT:
        closing = true;
        break;
    case WM_ERASEBKGND:
    case WM_NCACTIVATE:
        return TRUE;
    case WM_NCCALCSIZE:
        return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
        SetCapture(hwnd);
        break;
    case WM_LBUTTONUP:
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_XBUTTONUP:
    case WM_NCLBUTTONUP:
    case WM_NCRBUTTONUP:
    case WM_NCMBUTTONUP:
    case WM_NCXBUTTONUP:
        SetCapture(nullptr);
        break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

// 0x414CB0
bool DesktopWindow::Update() {
    return !closing;
}

// 0x414CC0
BOOL DesktopWindow::Show() {
    ::UpdateWindow(hwnd);
    return ShowWindow(hwnd, SW_SHOW);
}

// 0x414CE0
LRESULT CALLBACK DesktopWindow::WindowProc(HWND handle, UINT message,
                                           WPARAM wParam, LPARAM lParam) {
    DesktopWindow* window;
    if (message == WM_CREATE) {
        const auto& create = *reinterpret_cast<const CREATESTRUCTW*>(lParam);
        window = static_cast<DesktopWindow*>(create.lpCreateParams);
        SetWindowLongPtrA(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(window));
        window->hwnd = handle;
    } else {
        window = reinterpret_cast<DesktopWindow*>(GetWindowLongPtrA(handle, GWLP_USERDATA));
    }
    if (window)
        return window->OnMessage(message, wParam, lParam);
    return DefWindowProcW(handle, message, wParam, lParam);
}

RenderWindow::RenderWindow(WindowList& owner, aw::gfx::RenderSystem& renderer,
                           D3D9WindowDevice& graphics, aw::ui::Dpi& dpi)
    : DesktopWindow(owner), renderer(renderer), graphics(graphics), dpi(dpi) {}

// 0x414D40 is called by the deleting destructor at 0x40E220.
RenderWindow::~RenderWindow() {
    renderer.Free();
}

// 0x414DA0, recovered from disassembly.
bool RenderWindow::Create(const WindowOptions& requested) {
    if (!DesktopWindow::Create(requested) || graphics.Create(hwnd) != D3D_OK)
        return false;

    auto* resources = static_cast<aw::gfx::D3D9Resources*>(renderer.GetResources());
    auto* thread = static_cast<aw::gfx::D3D9Thread*>(renderer.GetThread());
    thread->AttachDevice(graphics.Device());
    resources->AttachDevice(graphics.Device());
    return true;
}

// 0x414E00. Constructing DpiChanged uses the existing typed object (0x414DF0).
LRESULT RenderWindow::OnMessage(UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_NCHITTEST) {
        const LRESULT hit = DefWindowProcW(hwnd, message, wParam, lParam);
        if (hit != HTCLIENT)
            return hit;

        POINT point{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        ScreenToClient(hwnd, &point);
        RECT client{};
        GetClientRect(hwnd, &client);
        const int captionSize = dpi.VirtualToPhysical(28);
        const RECT caption{client.left, client.top, client.right, client.top + captionSize};
        const RECT closeButton{client.right - captionSize, client.top,
                               client.right, client.top + captionSize};
        return PtInRect(&caption, point) && !PtInRect(&closeButton, point) ? HTCAPTION : hit;
    }

    if (message == WM_DPICHANGED) {
        const auto& rect = *reinterpret_cast<const RECT*>(lParam);
        const int width = rect.right - rect.left;
        const int height = rect.bottom - rect.top;
        SetWindowPos(hwnd, nullptr, rect.left, rect.top, width, height,
                     SWP_NOZORDER | SWP_NOACTIVATE);

        aw::MutexLock lock(renderMutex);
        aw::ui::DpiChanged changed;
        changed.dpi = HIWORD(wParam);
        aw::GetModuleSystem()->RunCallbacks(changed);
        graphics.parameters.BackBufferWidth = width;
        graphics.parameters.BackBufferHeight = height;
        graphics.Reset();
        owner.UpdateWindow(*this);
    }
    return DesktopWindow::OnMessage(message, wParam, lParam);
}

// 0x414FB0
bool RenderWindow::Update() {
    renderer.Render();
    aw::MutexLock lock(renderMutex);
    if (graphics.BeginFrame() == D3D_OK) {
        renderer.Present();
        const HRESULT result = graphics.Present();
        if (++frameCount == 1)
            Show();
        if (result == D3DERR_DEVICELOST) {
            renderer.Free();
            graphics.Reset();
        } else if (result == D3DERR_DEVICEHUNG) {
            MessageBoxA(hwnd, "D3D error in UI thread.", nullptr, MB_ICONERROR);
        }
    }
    return DesktopWindow::Update();
}

// Desktop setup in 0x40ED30. The caller supplies the window names.
DesktopWindowSetup OpenDesktopWindow(WindowList& windows, aw::ui::Dpi& dpi, aw::hk::Win32Input& input,
                                     std::wstring title, std::wstring className) {
    WindowOptions options;
    options.width = dpi.VirtualToPhysical(800);
    options.height = dpi.VirtualToPhysical(600);
    options.title = std::move(title);
    options.className = std::move(className);
    options.borderless = true;

    auto& modules = *aw::GetModuleMgr();
    auto& renderer = windows.Renderer();
    // 0x40CE70 and 0x40CF40 use the regular typed-module lookup and factory.
    auto& graphics = *modules.FindOrCreateModule<D3D9WindowDevice>();
    auto ownedWindow = std::make_unique<RenderWindow>(windows, renderer, graphics, dpi);
    auto* window = ownedWindow.get();
    if (!windows.Add(std::move(ownedWindow), options))
        return {};

    input.SetWindowHandle(window->NativeHandle());
    renderer.GetContext()->SetWindow(window->NativeHandle());
    return {window, renderer.GetResources()->LoadTexture(&desktopIcon, 3)};
}

} // namespace devldr
