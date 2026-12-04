#include "errorhandler.hpp"
#include "loaderdata.hpp"
#include "string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winternl.h>
#include <fmt/format.h>
#include <intrin.h>

#include <cstdint>
#include <cstdio>
#include <cwchar>

extern "C" __declspec(dllimport) LONG NTAPI NtQueryVirtualMemory(
    HANDLE, PVOID, int, PVOID, SIZE_T, PSIZE_T);

namespace aw {

std::string GetMemoryAddressInfo(void* address, bool* outValid, void* processHandle) {
    if (outValid) *outValid = false;
    const auto raw = reinterpret_cast<std::uintptr_t>(address);
    auto process = processHandle ? static_cast<HANDLE>(processHandle) : GetCurrentProcess();
    MEMORY_BASIC_INFORMATION region{};
    if (NtQueryVirtualMemory(process, address, 0, &region, sizeof(region), nullptr) < 0 ||
        (region.Protect & 0xf0) == 0)
        return fmt::format("{:#x}", raw);

    if (outValid) *outValid = true;
    const auto base = reinterpret_cast<std::uintptr_t>(region.AllocationBase);
    const auto offset = raw - base;
    // MemorySectionName returns a UNICODE_STRING followed by its characters.
    struct SectionName {
        UNICODE_STRING name;
        wchar_t storage[(1024 - sizeof(UNICODE_STRING)) / sizeof(wchar_t)];
    } section{};
    static_assert(sizeof(SectionName) == 1024);
    if (NtQueryVirtualMemory(process, region.AllocationBase, 2, &section, sizeof(section), nullptr) >= 0) {
        std::wstring_view path(section.name.Buffer, section.name.Length / sizeof(wchar_t));
        auto separator = path.find_last_of(L'\\');
        if (separator != path.npos) path.remove_prefix(separator + 1);
        return fmt::format("{}+{:x}", UTF16ToUTF8(path), offset);
    }

    static MEMORY_BASIC_INFORMATION cheatMemInfo{};
    if (!cheatMemInfo.AllocationBase)
        NtQueryVirtualMemory(process, reinterpret_cast<void*>(&GetMemoryAddressInfo), 0,
                             &cheatMemInfo, sizeof(cheatMemInfo), nullptr);
    if (region.AllocationBase == cheatMemInfo.AllocationBase)
        return fmt::format("{:#x}+{:x}", base, offset);
    return fmt::format("{:#x}", raw);
}

std::string GetContextRegisters(_CONTEXT* ctx) {
    char buf[512];
    std::snprintf(
        buf,
        sizeof(buf),
        "EAX: 0x%x\nECX: 0x%x\nEDX: 0x%x\nEBX: 0x%x\nESP: 0x%x\nEBP: 0x%x\nESI: 0x%x\nEDI: 0x%x\n",
        static_cast<unsigned int>(ctx->Eax),
        static_cast<unsigned int>(ctx->Ecx),
        static_cast<unsigned int>(ctx->Edx),
        static_cast<unsigned int>(ctx->Ebx),
        static_cast<unsigned int>(ctx->Esp),
        static_cast<unsigned int>(ctx->Ebp),
        static_cast<unsigned int>(ctx->Esi),
        static_cast<unsigned int>(ctx->Edi));
    return buf;
}

std::string GetCallStack(void** sp, void* stackLimit, void* stackBase, void* processHandle, int maxFrames) {
    std::string out;
    char hdr[32];
    std::snprintf(hdr, sizeof(hdr), "%x\n", static_cast<unsigned int>(reinterpret_cast<uintptr_t>(sp)));
    out += hdr;

    const auto spAddr = reinterpret_cast<uintptr_t>(sp);
    const auto limAddr = reinterpret_cast<uintptr_t>(stackLimit);
    const auto baseAddr = reinterpret_cast<uintptr_t>(stackBase);
    if (spAddr < limAddr || spAddr + sizeof(void*) > baseAddr) {
        return out;
    }

    for (void** cur = sp; reinterpret_cast<uintptr_t>(cur + 1) <= baseAddr && maxFrames > 0; ++cur) {
        bool valid = false;
        const std::string addrInfo = GetMemoryAddressInfo(*cur, &valid, processHandle);
        if (valid) {
            const unsigned int stackOff = static_cast<unsigned int>(baseAddr - reinterpret_cast<uintptr_t>(cur));
            const unsigned int rawVal = static_cast<unsigned int>(reinterpret_cast<uintptr_t>(*cur));
            char row[384];
            std::snprintf(row, sizeof(row), "%06x   %x   %s\n", stackOff, rawVal, addrInfo.c_str());
            out += row;
            --maxFrames;
        }
    }
    return out;
}

std::string GetExceptionInfo(_EXCEPTION_POINTERS* ex) {
    auto* tib = reinterpret_cast<NT_TIB*>(NtCurrentTeb());
    return GetExceptionInfo(
        ex->ExceptionRecord,
        ex->ContextRecord,
        tib->StackLimit,
        tib->StackBase,
        GetCurrentProcess());
}

std::string GetExceptionInfo(_EXCEPTION_RECORD* record, _CONTEXT* ctx, void* stackLimit, void* stackBase, void* processHandle) {
    std::string out = "Caught unhandled exception!\n\n";

    char line[256];
    std::snprintf(line, sizeof(line), "Code: 0x%x\n", static_cast<unsigned int>(record->ExceptionCode));
    out += line;

    const std::string exAddr = GetMemoryAddressInfo(record->ExceptionAddress, nullptr, processHandle);
    std::snprintf(line, sizeof(line), "Address: %s\n", exAddr.c_str());
    out += line;

    for (DWORD i = 0; i < record->NumberParameters; ++i) {
        std::snprintf(line, sizeof(line), "Parameters[%u]: 0x%x\n", static_cast<unsigned int>(i), static_cast<unsigned int>(record->ExceptionInformation[i]));
        out += line;
    }

    const uint64_t seed = GetLoaderData()->GetBinfuserSeed();
    std::snprintf(line, sizeof(line), "Seed: 0x%llx\n\n", static_cast<unsigned long long>(seed));
    out += line;

    if (ctx) {
        out += GetContextRegisters(ctx);
        out.push_back('\n');
        if (stackLimit && stackBase) {
            out += GetCallStack(
                reinterpret_cast<void**>(static_cast<uintptr_t>(ctx->Esp)),
                stackLimit,
                stackBase,
                processHandle,
                32);
            out.push_back('\n');
        }
    }
    return out;
}

void ErrorHandler(const char* message) {
    CONTEXT ctx{};
    RtlCaptureContext(&ctx);

    auto* tib = reinterpret_cast<NT_TIB*>(NtCurrentTeb());
    const uint64_t seed = GetLoaderData()->GetBinfuserSeed();
#ifdef _MSC_VER
    void* caller = _ReturnAddress();
#else
    void* caller = __builtin_return_address(0);
#endif
    const std::string addrInfo =
        GetMemoryAddressInfo(caller, nullptr, GetCurrentProcess());

    char header[512];
    std::snprintf(
        header,
        sizeof(header),
        "%s\nAddress: %s\nSeed: 0x%llx\n\n",
        message ? message : "Generic",
        addrInfo.c_str(),
        static_cast<unsigned long long>(seed));

    std::string text = header;
    text += GetContextRegisters(&ctx);
    text.push_back('\n');
    text += GetCallStack(
        reinterpret_cast<void**>(static_cast<uintptr_t>(ctx.Esp)),
        tib->StackLimit,
        tib->StackBase,
        GetCurrentProcess(),
        32);
    text += "\n\nPost this information on our forums using CTRL+C.";

    MessageBoxA(nullptr, text.c_str(), nullptr, MB_ICONERROR);
    ErrorHandlerFinish();
}

void ErrorHandlerFinish() {
    TerminateProcess(GetCurrentProcess(), 0);
}

} // namespace aw
