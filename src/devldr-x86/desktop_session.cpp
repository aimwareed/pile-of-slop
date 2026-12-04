#include "desktop_session.hpp"

#include "desktop_control_panel.hpp"
#include "desktop_ui.hpp"
#include "desktop_window.hpp"
#include "../aw-gfx-x86/rendersystem.hpp"
#include "../aw-hk-x86/win32input.hpp"
#include "../aw-core-x86/loaderdata.hpp"
#include "../aw-ui-x86/alias.hpp"
#include "../aw-ui-x86/context.hpp"

#include <windows.h>
#include <winternl.h>
#include <shellscalingapi.h>

#include <climits>
#include <cstring>
#include <iterator>
#include <utility>

namespace aw {

// The desktop input factory inlines Win32Input construction at 0x4059E0.
template<>
hk::InputBase* ModuleWithFactory<hk::InputBase>::CreateModule() {
    return new hk::Win32Input;
}

} // namespace aw

namespace devldr {
namespace {

extern "C" __declspec(dllimport) NTSTATUS NTAPI RtlAdjustPrivilege(
    ULONG, BOOLEAN, BOOLEAN, PBOOLEAN);

std::uint32_t volumeSerialNumber = 0x12345678u;

// Startup at 0x406450 also seeds loader identity, records the system-volume
// serial and enables the debug/loader privilege before constructing modules.
void InitializeLoaderRuntime() {
    aw::GetLoaderData()->Initialize(nullptr);

    wchar_t rootPath[4]{};
    const DWORD length = GetWindowsDirectoryW(rootPath,
                                               static_cast<UINT>(std::size(rootPath)));
    if (length >= 2 && rootPath[1] == L':') {
        wchar_t root[] = {rootPath[0], L':', L'\\', L'\0'};
        GetVolumeInformationW(root, nullptr, 0, &volumeSerialNumber,
                              nullptr, nullptr, nullptr, 0);
    }

    BOOLEAN previous = FALSE;
    RtlAdjustPrivilege(20 /* SeDebugPrivilege */, TRUE, FALSE, &previous);
}

// 0x4065C3 scans '+'-delimited command-line tokens and executes each one after
// the UI context has been constructed.
void ExecuteCommandLineCommands() {
    const char* cursor = GetCommandLineA();
    while (cursor && *cursor) {
        const char* begin = std::strchr(cursor, '+');
        if (!begin) {
            break;
        }
        ++begin;
        const char* end = std::strchr(begin, '+');
        if (!end) {
            end = begin + std::strlen(begin);
        }
        if (auto* context =
                aw::GetModuleMgr()->FindModule<aw::ui::Context>(false)) {
            const std::string command(begin, end);
            context->commands->ExecuteCommand(command.c_str(), 0);
        }
        cursor = end;
    }
}

} // namespace

class DesktopSession : public aw::Module<DesktopSession> {
public:
    DesktopSession(WindowList& windows, aw::ui::Context& context, aw::hk::Win32Input& input,
                   std::wstring title, std::wstring className)
        : windows(windows), context(context), input(input), title(std::move(title)),
          className(std::move(className)) {
        auto* modules = aw::GetModuleSystem();
        // Callback table reconstructed from 0x4067E0.
        modules->RegisterCallback(this, INT_MIN, aw::CallbackFlags::Default,
                                  &DesktopSession::OnCreateWindow);
        modules->RegisterCallback(this, 0, aw::CallbackFlags::Default, &DesktopSession::OnCreateUi);
        modules->RegisterCallback(this, -1000, aw::CallbackFlags::Default, &DesktopSession::OnShutdown);
        modules->RegisterCallback(this, 0, aw::CallbackFlags::Default,
                                  &DesktopSession::OnRegisterCommands);
        modules->RegisterCallback(this, 0, aw::CallbackFlags::Default,
                                  &DesktopSession::OnRenderFrame);
        modules->RegisterCallback(this, 0, aw::CallbackFlags::Default,
                                  &DesktopSession::OnLoadSelection);
        modules->RegisterCallback(this, -1, aw::CallbackFlags::Default,
                                  &DesktopSession::OnDesktopCommand);
    }

private:
    void OnCreateWindow(aw::CommonInit&) {
        window = OpenDesktopWindow(windows, context.dpi, input, title, className);
    }

    void OnCreateUi(aw::CommonInit&) {
        if (window.window)
            ui = std::make_unique<DesktopUi>(context, std::move(window.icon));
    }

    void OnShutdown(aw::CommonShutdown&) {
        if (ui)
            ui->DetachConsole();
    }

    void OnRegisterCommands(aw::ui::RegisterCommands& event) {
        if (ui)
            ui->OnRegisterCommands(event);
    }

    void OnRenderFrame(aw::gfx::RenderFrame&) {
        if (ui)
            ui->PollModuleFile();
    }

    void OnLoadSelection(LoadModuleSelection& event) {
        if (ui)
            ui->ApplyLoadSelection(event);
    }

    void OnDesktopCommand(DesktopCommandEvent& event) {
        if (ui)
            DispatchDesktopCommandEvent(*ui, event);
    }

    WindowList& windows;
    aw::ui::Context& context;
    aw::hk::Win32Input& input;
    std::wstring title;
    std::wstring className;
    DesktopWindowSetup window;
    std::unique_ptr<DesktopUi> ui;
};

// Process DPI setup at the start of 0x406450.
void EnableDesktopDpiAwareness() {
    // The startup code at 0x4064F4 retains the module until process exit.
    static const HMODULE shcore =
        LoadLibraryExW(L"shcore.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (shcore) {
        using SetAwareness = HRESULT (WINAPI*)(PROCESS_DPI_AWARENESS);
        const auto setAwareness = reinterpret_cast<SetAwareness>(
            GetProcAddress(shcore, "SetProcessDpiAwareness"));
        if (setAwareness) {
            setAwareness(PROCESS_PER_MONITOR_DPI_AWARE);
            return;
        }
    }
    SetProcessDPIAware();
}

bool RegisterDesktopSession(std::wstring title, std::wstring className) {
    auto& modules = *aw::GetModuleMgr();
    if (modules.FindModule<DesktopSession>())
        return true;

    // The setup callback at 0x4067E0 starts with the render system.
    modules.FindOrCreateModule<aw::gfx::RenderSystem>();

    // The setup callback saves the window manager at 0x405D5C for CommonInit.
    auto& windows = *modules.FindOrCreateModule<WindowList>();

    // The setup callback resolves input at 0x405F4A and UI context at 0x405F66.
    auto* input = dynamic_cast<aw::hk::Win32Input*>(modules.FindOrCreateModule<aw::hk::InputBase>());
    if (!input)
        return false;

    auto& context = *modules.FindOrCreateModule<aw::ui::Context>();
    new DesktopSession(windows, context, *input, std::move(title), std::move(className));
    return true;
}

// Module initialization at 0x40666D precedes the desktop loop at 0x4067A0.
void RunDesktopSession() {
    EnableDesktopDpiAwareness();
    InitializeLoaderRuntime();
    auto& modules = *aw::GetModuleSystem();
    modules.Init([](aw::ModuleSystem*) {
        RegisterDesktopSession(L"Dev Loader", L"DevLoaderDesktop");
    });
    ExecuteCommandLineCommands();
    RunDesktopMessageLoop(modules);
}

} // namespace devldr
