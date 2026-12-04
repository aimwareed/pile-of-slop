#include "linker_map.hpp"

#include <windows.h>

#include <algorithm>
#include <charconv>
#include <cstring>
#include <fstream>
#include <limits>
#include <utility>

namespace devldr {
namespace {

std::string_view Trim(std::string_view text) {
    while (!text.empty() &&
           (text.front() == ' ' || text.front() == '\t' ||
            text.front() == '\r' || text.front() == '\n')) {
        text.remove_prefix(1);
    }
    while (!text.empty() &&
           (text.back() == ' ' || text.back() == '\t' ||
            text.back() == '\r' || text.back() == '\n')) {
        text.remove_suffix(1);
    }
    return text;
}

std::optional<std::uint64_t> ParseHex(std::string_view text) {
    text = Trim(text);
    std::uint64_t value = 0;
    const auto [end, error] =
        std::from_chars(text.data(), text.data() + text.size(), value, 16);
    if (error != std::errc{} || end == text.data()) {
        return std::nullopt;
    }
    return value;
}

bool ConsumePrefix(std::string_view& line, std::string_view prefix) {
    line = Trim(line);
    if (!line.starts_with(prefix)) {
        return false;
    }
    line.remove_prefix(prefix.size());
    return true;
}

std::vector<std::string_view> Tokens(std::string_view line) {
    std::vector<std::string_view> result;
    line = Trim(line);
    while (!line.empty()) {
        const auto separator = line.find_first_of(" \t");
        result.push_back(line.substr(0, separator));
        if (separator == std::string_view::npos) {
            break;
        }
        line.remove_prefix(separator);
        line = Trim(line);
    }
    return result;
}

bool ParseSectionOffset(std::string_view token, std::uint16_t& section,
                        std::uint32_t& offset) {
    const auto colon = token.find(':');
    if (colon == std::string_view::npos) {
        return false;
    }
    const auto parsedSection = ParseHex(token.substr(0, colon));
    const auto parsedOffset = ParseHex(token.substr(colon + 1));
    if (!parsedSection || !parsedOffset ||
        *parsedSection > std::numeric_limits<std::uint16_t>::max() ||
        *parsedOffset > std::numeric_limits<std::uint32_t>::max()) {
        return false;
    }
    section = static_cast<std::uint16_t>(*parsedSection);
    offset = static_cast<std::uint32_t>(*parsedOffset);
    return true;
}

template<typename T>
const T* At(const std::vector<std::byte>& bytes, std::size_t offset) {
    if (offset > bytes.size() || sizeof(T) > bytes.size() - offset) {
        return nullptr;
    }
    return reinterpret_cast<const T*>(bytes.data() + offset);
}

} // namespace

const MapSection* LinkerMap::FindSection(std::uint16_t index) const {
    const auto found = std::find_if(sections.begin(), sections.end(),
                                    [index](const MapSection& section) {
                                        return section.index == index;
                                    });
    return found == sections.end() ? nullptr : &*found;
}

const MapSymbol* LinkerMap::FindSymbol(std::string_view symbolName) const {
    const auto found = std::find_if(symbols.begin(), symbols.end(),
                                    [symbolName](const MapSymbol& symbol) {
                                        return symbol.name == symbolName;
                                    });
    return found == symbols.end() ? nullptr : &*found;
}

// The original at 0x469010 recognizes the MSVC .map preamble lines
// "Timestamp is", "Preferred load address is", "Start", "Address",
// "entry point at", and "Static symbols".
std::optional<LinkerMap> ParseLinkerMap(std::string_view contents) {
    LinkerMap map;
    bool sawStart = false;
    bool inStaticSymbols = false;

    while (!contents.empty()) {
        const auto newline = contents.find('\n');
        std::string_view line = contents.substr(0, newline);
        contents.remove_prefix(newline == std::string_view::npos
                                   ? contents.size()
                                   : newline + 1);
        line = Trim(line);
        if (line.empty()) {
            continue;
        }

        if (ConsumePrefix(line, "Timestamp is ")) {
            if (const auto value = ParseHex(line)) {
                map.timestamp = static_cast<std::uint32_t>(*value);
            }
            continue;
        }
        if (ConsumePrefix(line, "Preferred load address is ")) {
            if (const auto value = ParseHex(line)) {
                map.preferredLoadAddress = *value;
            }
            continue;
        }
        if (ConsumePrefix(line, "Start")) {
            sawStart = true;
            inStaticSymbols = false;
            continue;
        }
        if (ConsumePrefix(line, "entry point at")) {
            inStaticSymbols = true;
            continue;
        }
        if (ConsumePrefix(line, "Static symbols")) {
            inStaticSymbols = true;
            continue;
        }
        if (ConsumePrefix(line, "Address")) {
            continue;
        }

        const auto tokens = Tokens(line);
        if (tokens.empty()) {
            continue;
        }

        MapSection section;
        if (!inStaticSymbols &&
            ParseSectionOffset(tokens.front(), section.index, section.start) &&
            tokens.size() >= 2) {
            const auto length = ParseHex(tokens.size() > 2 ? tokens[2] : tokens[1]);
            if (length) {
                section.length = static_cast<std::uint32_t>(*length);
            }
            std::size_t nameIndex = tokens.size() > 2 ? 3 : 2;
            if (nameIndex < tokens.size()) {
                section.name = tokens[nameIndex];
            }
            map.sections.push_back(std::move(section));
            sawStart = true;
            continue;
        }

        MapSymbol symbol;
        if (tokens.size() < 3 ||
            !ParseSectionOffset(tokens.front(), symbol.section,
                                symbol.offset)) {
            continue;
        }

        constexpr std::size_t addressIndex = 2;
        symbol.name = tokens[1];
        if (addressIndex < tokens.size()) {
            if (const auto address = ParseHex(tokens[addressIndex])) {
                symbol.address = *address;
            }
        }
        const auto flags = std::find_if(
            tokens.begin() + static_cast<std::ptrdiff_t>(addressIndex),
            tokens.end(), [](std::string_view token) {
                return token == "f" || token == "i";
            });
        symbol.isFunction = flags != tokens.end() && *flags == "f";
        if (flags != tokens.end() && flags + 1 != tokens.end()) {
            symbol.object = std::string(*(flags + 1));
        }
        map.symbols.push_back(std::move(symbol));
    }

    if (!sawStart) {
        return std::nullopt;
    }
    std::sort(map.symbols.begin(), map.symbols.end(),
              [](const MapSymbol& left, const MapSymbol& right) {
                  return left.section < right.section ||
                         (left.section == right.section &&
                          left.offset < right.offset);
              });
    return map;
}

std::optional<CoffImage> CoffImage::Load(const wchar_t* path) {
    const HANDLE file = CreateFileW(path, GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE |
                                        FILE_SHARE_DELETE,
                                    nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return std::nullopt;
    }

    LARGE_INTEGER length{};
    if (!GetFileSizeEx(file, &length) || length.QuadPart < 0 ||
        static_cast<unsigned long long>(length.QuadPart) >
            std::numeric_limits<std::size_t>::max()) {
        CloseHandle(file);
        return std::nullopt;
    }

    std::vector<std::byte> bytes(static_cast<std::size_t>(length.QuadPart));
    DWORD read = 0;
    const bool ok = ReadFile(file, bytes.data(),
                             static_cast<DWORD>(bytes.size()), &read, nullptr);
    CloseHandle(file);
    if (!ok || read != bytes.size()) {
        return std::nullopt;
    }
    return FromBytes(std::move(bytes));
}

std::optional<CoffImage> CoffImage::FromBytes(
    std::vector<std::byte> input) {
    if (input.size() < sizeof(IMAGE_DOS_HEADER)) {
        return std::nullopt;
    }
    const auto* dos = At<IMAGE_DOS_HEADER>(input, 0);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) {
        return std::nullopt;
    }
    const std::size_t ntOffset = static_cast<std::size_t>(dos->e_lfanew);
    const auto* nt = At<IMAGE_NT_HEADERS32>(input, ntOffset);
    if (!nt || nt->Signature != IMAGE_NT_SIGNATURE) {
        return std::nullopt;
    }

    CoffImage image;
    image.bytes = std::move(input);
    return image;
}

bool CoffImage::Is64Bit() const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* headers = dos ? At<IMAGE_NT_HEADERS32>(
                                   bytes, static_cast<std::size_t>(dos->e_lfanew))
                             : nullptr;
    return headers && headers->FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64;
}

bool CoffImage::Is32Bit() const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* headers = dos ? At<IMAGE_NT_HEADERS32>(
                                   bytes, static_cast<std::size_t>(dos->e_lfanew))
                             : nullptr;
    return headers && headers->FileHeader.Machine == IMAGE_FILE_MACHINE_I386;
}

std::uint32_t CoffImage::Timestamp() const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* headers = dos ? At<IMAGE_NT_HEADERS32>(
                                   bytes, static_cast<std::size_t>(dos->e_lfanew))
                             : nullptr;
    return headers ? headers->FileHeader.TimeDateStamp : 0;
}

std::uint32_t CoffImage::SizeOfImage() const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* headers = dos ? At<IMAGE_NT_HEADERS32>(
                                   bytes, static_cast<std::size_t>(dos->e_lfanew))
                             : nullptr;
    if (!headers) {
        return 0;
    }
    return headers->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC
               ? reinterpret_cast<const IMAGE_NT_HEADERS64*>(headers)
                     ->OptionalHeader.SizeOfImage
               : headers->OptionalHeader.SizeOfImage;
}

std::optional<std::uint32_t> CoffImage::RvaToFileOffset(
    std::uint32_t rva) const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* nt = dos ? At<IMAGE_NT_HEADERS32>(
                               bytes, static_cast<std::size_t>(dos->e_lfanew))
                         : nullptr;
    if (!nt) {
        return std::nullopt;
    }
    const std::size_t sectionOffset =
        reinterpret_cast<const std::byte*>(nt) - bytes.data() +
        offsetof(IMAGE_NT_HEADERS32, OptionalHeader) +
        nt->FileHeader.SizeOfOptionalHeader;
    for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index) {
        const auto* section =
            At<IMAGE_SECTION_HEADER>(bytes, sectionOffset + index * sizeof(IMAGE_SECTION_HEADER));
        if (!section) {
            break;
        }
        const DWORD span =
            std::max(section->Misc.VirtualSize, section->SizeOfRawData);
        if (rva >= section->VirtualAddress &&
            rva < section->VirtualAddress + span) {
            const std::uint32_t delta = rva - section->VirtualAddress;
            if (delta >= section->SizeOfRawData) {
                return std::nullopt;
            }
            return section->PointerToRawData + delta;
        }
    }
    return rva < nt->OptionalHeader.SizeOfHeaders
               ? std::optional<std::uint32_t>(rva)
               : std::nullopt;
}

std::optional<std::uint32_t> CoffImage::VaToFileOffset(
    std::uint32_t va) const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* nt = dos ? At<IMAGE_NT_HEADERS32>(
                               bytes, static_cast<std::size_t>(dos->e_lfanew))
                         : nullptr;
    if (!nt) {
        return std::nullopt;
    }
    const std::uint32_t imageBase =
        nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC
            ? static_cast<std::uint32_t>(
                  reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                      ->OptionalHeader.ImageBase)
            : nt->OptionalHeader.ImageBase;
    return va < imageBase ? std::nullopt
                          : RvaToFileOffset(va - imageBase);
}

std::optional<std::uint32_t> CoffImage::FileOffsetToRva(
    std::uint32_t offset) const {
    const auto* dos = At<IMAGE_DOS_HEADER>(bytes, 0);
    const auto* nt = dos ? At<IMAGE_NT_HEADERS32>(
                               bytes, static_cast<std::size_t>(dos->e_lfanew))
                         : nullptr;
    if (!nt) {
        return std::nullopt;
    }
    const std::size_t sectionOffset =
        reinterpret_cast<const std::byte*>(nt) - bytes.data() +
        offsetof(IMAGE_NT_HEADERS32, OptionalHeader) +
        nt->FileHeader.SizeOfOptionalHeader;
    for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index) {
        const auto* section =
            At<IMAGE_SECTION_HEADER>(bytes, sectionOffset + index * sizeof(IMAGE_SECTION_HEADER));
        if (!section) {
            break;
        }
        if (offset >= section->PointerToRawData &&
            offset < section->PointerToRawData + section->SizeOfRawData) {
            return section->VirtualAddress +
                   (offset - section->PointerToRawData);
        }
    }
    return offset < nt->OptionalHeader.SizeOfHeaders
               ? std::optional<std::uint32_t>(offset)
               : std::nullopt;
}

} // namespace devldr
