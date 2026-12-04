#include "diagnostics.hpp"

#include "linker_map.hpp"

#include <winternl.h>

#include <algorithm>
#include <array>
#include <cstring>
#include <memory>
#include <system_error>

#include <fmt/core.h>

#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/string.hpp"

extern "C" {
__declspec(dllimport) NTSTATUS NTAPI NtQueryVirtualMemory(
    HANDLE, PVOID, int, PVOID, SIZE_T, PSIZE_T);
}

namespace devldr {
namespace {

constexpr int memoryBasicInformation = 0;
constexpr int memorySectionName = 2;

struct SectionNameInformation {
    UNICODE_STRING name;
    wchar_t buffer[512];
};

std::string NarrowModuleName(std::wstring_view path) {
    const auto slash = path.find_last_of(L"\\/");
    if (slash != std::wstring_view::npos) {
        path.remove_prefix(slash + 1);
    }
    return aw::UTF16ToUTF8(path);
}

} // namespace

DiagnosticTimestamp::DiagnosticTimestamp() {
    FILETIME value{};
    GetSystemTimePreciseAsFileTime(&value);
    fileTime =
        (static_cast<std::uint64_t>(value.dwHighDateTime) << 32) |
        value.dwLowDateTime;
}

std::optional<std::uintptr_t> FindPattern(
    std::span<const std::byte> haystack, std::span<const PatternByte> pattern,
    std::uintptr_t baseAddress) {
    if (pattern.empty() || pattern.size() > haystack.size()) {
        return std::nullopt;
    }
    for (std::size_t offset = 0;
         offset <= haystack.size() - pattern.size(); ++offset) {
        bool matched = true;
        for (std::size_t index = 0; index < pattern.size(); ++index) {
            const auto actual = static_cast<std::uint8_t>(haystack[offset + index]);
            const auto& expected = pattern[index];
            if ((actual & expected.mask) !=
                (expected.value & expected.mask)) {
                matched = false;
                break;
            }
        }
        if (matched) {
            return baseAddress + offset;
        }
    }
    return std::nullopt;
}

std::uintptr_t DecodeRipRelative32(std::uintptr_t instruction,
                                   std::size_t displacementOffset) {
    std::int32_t displacement = 0;
    std::memcpy(&displacement,
                reinterpret_cast<const void*>(instruction + displacementOffset),
                sizeof(displacement));
    return instruction + displacementOffset + sizeof(displacement) +
           static_cast<std::intptr_t>(displacement);
}

MemoryRegionDescription DescribeAddress(HANDLE process,
                                        std::uintptr_t address) {
    MemoryRegionDescription description;
    MEMORY_BASIC_INFORMATION basic{};
    if (NtQueryVirtualMemory(process,
                             reinterpret_cast<void*>(address),
                             memoryBasicInformation, &basic, sizeof(basic),
                             nullptr) < 0 ||
        (basic.Type & 0xf0) == 0) {
        return description;
    }

    description.mapped = true;
    description.base =
        reinterpret_cast<std::uintptr_t>(basic.AllocationBase);
    description.size = basic.RegionSize;

    SectionNameInformation section{};
    SIZE_T returned = 0;
    if (NtQueryVirtualMemory(process, basic.AllocationBase, memorySectionName,
                             &section, sizeof(section), &returned) >= 0 &&
        section.name.Buffer && section.name.Length) {
        description.modulePath.assign(
            section.name.Buffer,
            section.name.Length / sizeof(wchar_t));
    }
    return description;
}

std::string FormatTracedAddresses(
    HANDLE process, std::span<const std::uintptr_t> addresses,
    std::span<const std::uint32_t> hashPrefixes) {
    std::string result;
    const auto append = [&result](std::string text) {
        if (!result.empty()) {
            result.push_back('\n');
        }
        result += std::move(text);
    };

    for (std::size_t index = 0; index < addresses.size(); ++index) {
        const std::uintptr_t address = addresses[index];
        const auto region = DescribeAddress(process, address);
        if (!region.mapped) {
            append(fmt::format("{:#x}", address));
            continue;
        }

        const auto module = NarrowModuleName(region.modulePath);
        if (module.empty()) {
            append(fmt::format("{}+{:#x}", region.base,
                               address - region.base));
            continue;
        }
        if (index < hashPrefixes.size() && hashPrefixes[index] != 0) {
            append(fmt::format("{}+{:#x} [{}] {:#x}", module,
                               address - region.base,
                               aw::Crc32Str(module.c_str()),
                               hashPrefixes[index]));
        } else {
            append(fmt::format("{}+{:#x}", module, address - region.base));
        }
    }
    return result;
}

std::string FormatExceptionDiagnostics(
    HANDLE process, const CONTEXT& context,
    const EXCEPTION_RECORD& exception, std::string_view operation) {
    std::array<std::uintptr_t, 8> trace{
        reinterpret_cast<std::uintptr_t>(exception.ExceptionAddress),
        static_cast<std::uintptr_t>(context.Eip),
        static_cast<std::uintptr_t>(context.Esp),
        static_cast<std::uintptr_t>(context.Ebp),
        static_cast<std::uintptr_t>(context.Eax),
        static_cast<std::uintptr_t>(context.Ebx),
        static_cast<std::uintptr_t>(context.Ecx),
        static_cast<std::uintptr_t>(context.Edx),
    };

    std::string result;
    if (!operation.empty()) {
        result = std::string(operation);
        result += '\n';
    }
    result += fmt::format(
        "exception {:#x} at {:#x}\neip={:#x} esp={:#x} ebp={:#x}",
        exception.ExceptionCode,
        reinterpret_cast<std::uintptr_t>(exception.ExceptionAddress),
        context.Eip, context.Esp, context.Ebp);
    const auto traceText = FormatTracedAddresses(process, trace);
    if (!traceText.empty()) {
        result += '\n';
        result += traceText;
    }
    return result;
}

std::optional<ResolvedSymbol> ResolveMapSymbol(
    const LinkerMap& map, std::uint32_t imageBase, std::uint32_t symbolHash) {
    for (const auto& symbol : map.symbols) {
        if (!symbol.isFunction ||
            aw::Crc32Str(symbol.name.c_str()) != symbolHash) {
            continue;
        }
        return ResolvedSymbol{
            imageBase + symbol.address,
            symbol.name,
            symbol.object,
        };
    }
    return std::nullopt;
}

} // namespace devldr
