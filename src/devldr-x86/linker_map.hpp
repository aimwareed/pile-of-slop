#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace devldr {

struct MapSection {
    std::uint16_t index = 0;
    std::uint32_t start = 0;
    std::uint32_t length = 0;
    std::string name;
};

struct MapSymbol {
    std::uint16_t section = 0;
    std::uint32_t offset = 0;
    std::string name;
    std::uint64_t address = 0;
    bool isFunction = false;
    std::string object;
};

// Layout recovered from the parser at 0x469010. The parser mutates a private
// NUL-terminated copy of the .map file, matching the original pointer-based
// parser while exposing stable owning strings to the rest of DevLdr.
struct LinkerMap {
    std::uint32_t timestamp = 0;
    std::uint64_t preferredLoadAddress = 0;
    std::vector<MapSection> sections;
    std::vector<MapSymbol> symbols;

    const MapSection* FindSection(std::uint16_t index) const;
    const MapSymbol* FindSymbol(std::string_view name) const;
};

std::optional<LinkerMap> ParseLinkerMap(std::string_view contents);

// Small PE/COFF view used by the map parser at 0x469710-0x469830. The loader
// keeps the complete file alive because section names and mapped bytes are
// addressed directly from the original file image.
class CoffImage {
public:
    static std::optional<CoffImage> Load(const wchar_t* path);
    static std::optional<CoffImage> FromBytes(std::vector<std::byte> bytes);

    bool Is64Bit() const;
    bool Is32Bit() const;
    std::uint32_t Timestamp() const;
    std::uint32_t SizeOfImage() const;
    std::optional<std::uint32_t> RvaToFileOffset(
        std::uint32_t rva) const;
    std::optional<std::uint32_t> VaToFileOffset(std::uint32_t va) const;
    std::optional<std::uint32_t> FileOffsetToRva(
        std::uint32_t offset) const;
    const std::vector<std::byte>& Bytes() const { return bytes; }
    std::vector<std::byte>& Bytes() { return bytes; }

private:
    std::vector<std::byte> bytes;
};

} // namespace devldr
