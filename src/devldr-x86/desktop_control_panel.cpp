#include "desktop_control_panel.hpp"

#include <windows.h>
#include <winternl.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <fmt/core.h>

#include "../aw-core-x86/string.hpp"
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/editbox.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/text.hpp"
#include "../aw-ui-x86/variablemgr.hpp"
#include "../aw-ui-x86/window.hpp"

namespace devldr {
namespace {

constexpr int panelWidth = 200;
constexpr int panelHeight = 600;
constexpr int loadGroupHeight = 600 - 28;
constexpr NTSTATUS statusInfoLengthMismatch = static_cast<NTSTATUS>(0xC0000004L);

struct SystemProcessInformation {
    ULONG nextEntryOffset;
    ULONG numberOfThreads;
    LARGE_INTEGER workingSetPrivateSize;
    ULONG hardFaultCount;
    ULONG numberOfThreadsHighWatermark;
    ULONGLONG cycleTime;
    LARGE_INTEGER createTime;
    LARGE_INTEGER userTime;
    LARGE_INTEGER kernelTime;
    UNICODE_STRING imageName;
    LONG basePriority;
    HANDLE uniqueProcessId;
    HANDLE inheritedFromUniqueProcessId;
    ULONG handleCount;
    ULONG sessionId;
    ULONG_PTR uniqueProcessKey;
};

using NtQuerySystemInformationFn = NTSTATUS(NTAPI*)(
    ULONG, PVOID, ULONG, PULONG);

bool LessNoCase(const std::string& left, std::string& right) {
    return _stricmp(left.c_str(), right.c_str()) < 0;
}

std::string CurrentOption(aw::ui::Combobox& box) {
    if (box.GetOptionsCount() <= 0 || box.GetValue() < 0) {
        return {};
    }
    return box.GetSelectedOption();
}

void SelectExisting(aw::ui::Combobox& box, const std::string& previous,
                    const std::vector<std::string>& options) {
    box.SetOptions(options);
    const auto found = std::find(options.begin(), options.end(), previous);
    if (found != options.end()) {
        box.SetValue(static_cast<int>(found - options.begin()));
    }
}

void LoadModuleButton(void* argument) {
    static_cast<DesktopControlPanel*>(argument)->QueueModuleLoad();
}

bool ReadProcessList(std::vector<std::string>& names) {
    static const auto query = reinterpret_cast<NtQuerySystemInformationFn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtQuerySystemInformation"));
    if (!query) {
        return false;
    }

    ULONG capacity = 4096;
    std::unique_ptr<std::byte[]> buffer;
    NTSTATUS status = statusInfoLengthMismatch;
    while (status == statusInfoLengthMismatch) {
        buffer = std::make_unique<std::byte[]>(capacity);
        status = query(5 /* SystemProcessInformation */, buffer.get(), capacity, nullptr);
        if (status == statusInfoLengthMismatch) {
            capacity *= 2;
        }
    }
    if (status < 0) {
        return false;
    }

    names.clear();
    for (auto* current = reinterpret_cast<const SystemProcessInformation*>(buffer.get());
         current; ) {
        if (current->imageName.Length != 0 && current->imageName.Buffer) {
            names.push_back(aw::UTF16ToUTF8(&current->imageName));
        }
        if (current->nextEntryOffset == 0) {
            break;
        }
        current = reinterpret_cast<const SystemProcessInformation*>(
            reinterpret_cast<const std::byte*>(current) + current->nextEntryOffset);
    }

    std::sort(names.begin(), names.end(), LessNoCase);
    names.erase(std::unique(names.begin(), names.end()), names.end());
    return true;
}

} // namespace

// DesktopControlPanel construction in 0x411F40.
DesktopControlPanel::DesktopControlPanel(aw::ui::Context& context)
    : Window(&context) {
    SetName({}, "ldr");
    SetActive(true);
    SetRect(context.dpi.VirtualToPhysical(panelHeight), 0, panelWidth, panelHeight);
    movementDisabled = true;
    roundedCorners = false;
    showOutline = false;
    showShadow = false;
    headerHeight = 28;
    AddHeaderButton(aw::ui::WindowExitButton(this, [](aw::ui::Window*) {
        RequestDesktopStop();
    }));

    loadGroup = new aw::ui::Groupbox(this);
    loadGroup->SetName("Load");
    loadGroup->SetRect(0, 0, panelWidth, loadGroupHeight);

    process = new aw::ui::Combobox(loadGroup);
    process->SetName("Process", "process");
    module = new aw::ui::Combobox(loadGroup);
    module->SetName("Module", "module");
    method = new aw::ui::Combobox(loadGroup);
    method->SetName("Method", "method");
    method->SetOptions({
        "Thread",
        "PeekMessageW (steam)",
        "PeekMessageA (steam)",
        "PeekMessageW (origin)",
        "PeekMessageA (origin)",
        "VirtualFree (eac)",
        "Instrumentation",
        "Map Only",
    });

    seed = new aw::ui::Editbox(loadGroup);
    seed->SetName("Seed", {});
    seed->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    debugMode = new aw::ui::Checkbox(loadGroup);
    debugMode->SetName("Debug mode", "debugmode");
    debugMode->SetValue(false);
    debugMode->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    exitAfterLoad = new aw::ui::Checkbox(loadGroup);
    exitAfterLoad->SetName("Exit after loading module", "exitload");
    exitAfterLoad->SetValue(false);
    exitAfterLoad->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    mapSyscalls = new aw::ui::Checkbox(loadGroup);
    mapSyscalls->SetName("Map direct syscalls", "mapsyscall");
    mapSyscalls->SetValue(false);
    mapSyscalls->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    loadModule = new aw::ui::Button(loadGroup);
    loadModule->SetName("Load Module");
    loadModule->SetHeight(28);
    loadModule->SetCallback(&LoadModuleButton, this);

    loadDriver = new aw::ui::Button(loadGroup);
    loadDriver->SetName("Load Driver");
    loadDriver->SetHeight(28);
    loadDriver->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    driverStatus = new aw::ui::Text(loadGroup);
    driverStatus->SetText("Driver is not loaded");
    driverStatus->SetHeight(20);
    driverStatus->SetFlag(aw::ui::ObjectFlag::Hidden, true, false);

    RefreshProcesses();
    RefreshModules();
}

// 0x413230 and 0x413360 release the final child controls before Window teardown.
DesktopControlPanel::~DesktopControlPanel() = default;

// Update path at 0x413740.
void DesktopControlPanel::Update(aw::ui::ObjectUpdate& update) {
    SetRect(update.CalcDpi(600), 0, panelWidth, panelHeight);

    const bool processWasOpen = process->IsOpen();
    const bool moduleWasOpen = module->IsOpen();
    aw::ui::Window::Update(update);
    if (!processWasOpen && process->IsOpen()) {
        RefreshProcesses();
    }
    if (!moduleWasOpen && module->IsOpen()) {
        RefreshModules();
    }

    if (process->GetSelectedOption().empty() || module->GetSelectedOption().empty()) {
        return;
    }

    auto selected = process->GetSelectedOption();
    if (selected == selectedProcess) {
        return;
    }
    selectedProcess = std::move(selected);

    LoadModuleSelection event;
    event.process = selectedProcess;
    event.module = module->GetSelectedOption();
    event.method = method->GetValue();
    event.debugMode = debugMode->GetValue();
    event.exitAfterLoad = exitAfterLoad->GetValue();
    event.mapSyscalls = mapSyscalls->GetValue();
    aw::GetModuleSystem()->RunCallbacks(event);
}

// 0x413A50 enumerates matching DLL names in the current directory.
void DesktopControlPanel::RefreshModules() {
    std::vector<std::string> options;
    const std::string previous = CurrentOption(*module);

    WIN32_FIND_DATAA data{};
    const HANDLE find = FindFirstFileA("*.dll", &data);
    if (find != INVALID_HANDLE_VALUE) {
        do {
            options.emplace_back(data.cFileName);
        } while (FindNextFileA(find, &data));
        FindClose(find);
    }
    SelectExisting(*module, previous, options);
}

// 0x413CB0 collects process image names and removes duplicate entries.
void DesktopControlPanel::RefreshProcesses() {
    std::vector<std::string> options;
    const std::string previous = CurrentOption(*process);
    if (ReadProcessList(options)) {
        SelectExisting(*process, previous, options);
    }
}

// 0x413530 formats the selected fields for the command registered at 0x40F680.
void DesktopControlPanel::QueueModuleLoad() {
    context->variables->SaveConfig(context->config);
    const std::string processName = process->GetSelectedOption();
    const std::string moduleName = module->GetSelectedOption();
    const int injectionMethod = method->GetValue();
    const bool debug = debugMode->GetValue();
    const bool exitLoad = exitAfterLoad->GetValue();
    const bool map = mapSyscalls->GetValue();
    const auto command = fmt::format("loadmodule {} {} {} {} {} {}",
                                     processName, moduleName, injectionMethod,
                                     debug ? 1 : 0, exitLoad ? 1 : 0, map ? 1 : 0);
    context->commands->ExecuteCommand(command.c_str(), 0);
}

} // namespace devldr
