#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace devldr {

struct PatternByte {
    std::uint8_t value = 0;
    std::uint8_t mask = 0xff;
};

struct MemoryRegionDescription {
    std::uintptr_t base = 0;
    std::size_t size = 0;
    bool mapped = false;
    std::wstring modulePath;
};

// 0x467EE0 initial timestamp/context record used by the map analyzer.
struct DiagnosticTimestamp {
    std::uint32_t reserved0 = 0;
    std::uint32_t reserved1 = 0;
    std::uint32_t reserved2 = 0;
    std::uint32_t valid = 1;
    std::uint32_t reserved4 = 0;
    std::uint32_t reserved5 = 0;
    std::uint64_t fileTime = 0;

    DiagnosticTimestamp();
};

// 0x465060. Bytes with a zero mask are wildcards in the original scanner.
std::optional<std::uintptr_t> FindPattern(
    std::span<const std::byte> haystack, std::span<const PatternByte> pattern,
    std::uintptr_t baseAddress = 0);

// 0x465180. Returns the absolute address of an x86 mov rip-relative operand.
std::uintptr_t DecodeRipRelative32(std::uintptr_t instruction,
                                   std::size_t displacementOffset);

// 0x466790. Resolves a remote address to its owning section and module.
MemoryRegionDescription DescribeAddress(HANDLE process,
                                        std::uintptr_t address);

// 0x4653C0 and 0x465D20. Return the human-readable diagnostic text emitted
// by the original loader. They are intentionally separate from console
// routing so the same report can be logged or sent to the desktop console.
std::string FormatTracedAddresses(
    HANDLE process, std::span<const std::uintptr_t> addresses,
    std::span<const std::uint32_t> hashPrefixes = {});
std::string FormatExceptionDiagnostics(
    HANDLE process, const CONTEXT& context,
    const EXCEPTION_RECORD& exception, std::string_view operation = {});

struct ResolvedSymbol {
    std::uint64_t address = 0;
    std::string name;
    std::string object;
};

// 0x466C70/0x466DA0 resolve exported or map-file names for a module loaded at
// a preferred base. The returned names are owned, unlike the original parser's
// pointers into the mapped PE.
std::optional<ResolvedSymbol> ResolveMapSymbol(
    const class LinkerMap& map, std::uint32_t imageBase,
    std::uint32_t symbolHash);

} // namespace devldr
