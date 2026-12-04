#include "image_analysis.hpp"

#include <windows.h>

#include <algorithm>
#include <bit>
#include <cstring>
#include <utility>

namespace devldr {
namespace {

std::optional<std::string> ReadTextFile(const wchar_t* path) {
    const HANDLE file = CreateFileW(path, GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE,
                                    nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return std::nullopt;
    }
    LARGE_INTEGER length{};
    if (!GetFileSizeEx(file, &length) || length.QuadPart < 0) {
        CloseHandle(file);
        return std::nullopt;
    }
    std::string text(static_cast<std::size_t>(length.QuadPart), '\0');
    DWORD read = 0;
    const bool ok = ReadFile(file, text.data(), static_cast<DWORD>(text.size()),
                             &read, nullptr);
    CloseHandle(file);
    if (!ok || read != text.size()) {
        return std::nullopt;
    }
    return text;
}

} // namespace

bool ImageAnalysis::Load(const wchar_t* imagePath, const wchar_t* mapPath) {
    const auto loadedImage = CoffImage::Load(imagePath);
    const auto text = ReadTextFile(mapPath);
    if (!loadedImage || !text) {
        return false;
    }
    const auto parsedMap = ParseLinkerMap(*text);
    if (!parsedMap) {
        return false;
    }
    image = *loadedImage;
    linkerMap = *parsedMap;
    functions.clear();
    addressCache.clear();
    for (const auto& symbol : linkerMap.symbols) {
        if (!symbol.isFunction) {
            continue;
        }
        const std::uint32_t address =
            static_cast<std::uint32_t>(symbol.address);
        auto& function = functions.emplace_back();
        function.address = address;
        function.name = symbol.name;
        function.object = symbol.object;
        const auto section = linkerMap.FindSection(symbol.section);
        function.size = section && symbol.offset < section->length
                            ? section->length - symbol.offset
                            : 0;
    }
    std::sort(functions.begin(), functions.end(),
              [](const FunctionAnalysis& left,
                 const FunctionAnalysis& right) {
                  return left.address < right.address;
              });
    return true;
}

bool ImageAnalysis::Load(std::vector<std::byte> imageBytes,
                         LinkerMap parsedMap) {
    auto parsedImage = CoffImage::FromBytes(std::move(imageBytes));
    if (!parsedImage) {
        return false;
    }
    image = std::move(*parsedImage);
    linkerMap = std::move(parsedMap);
    functions.clear();
    addressCache.clear();
    for (const auto& symbol : linkerMap.symbols) {
        if (symbol.isFunction) {
            auto& function = functions.emplace_back();
            function.address = static_cast<std::uint32_t>(symbol.address);
            function.name = symbol.name;
            function.object = symbol.object;
        }
    }
    return true;
}

// 0x46C210. The cached path is represented by addressCache; exact symbol-base
// lookups come from the parsed map and section/index metadata.
FunctionAnalysis* ImageAnalysis::FindFunctionByAddress(std::uint32_t address,
                                                       bool cacheResult) {
    if (cacheResult) {
        if (const auto found = addressCache.find(address);
            found != addressCache.end()) {
            return &functions[found->second];
        }
    }

    auto found = std::upper_bound(
        functions.begin(), functions.end(), address,
        [](std::uint32_t value, const FunctionAnalysis& function) {
            return value < function.address;
        });
    if (found == functions.begin()) {
        return nullptr;
    }
    --found;
    if (found->size && address >= found->address + found->size) {
        return nullptr;
    }
    if (cacheResult) {
        addressCache.emplace(address,
                             static_cast<std::size_t>(found - functions.begin()));
    }
    return &*found;
}

std::optional<std::uint32_t> ImageAnalysis::TranslateAddress(
    std::uint32_t address) const {
    if (!image) {
        return std::nullopt;
    }
    return image->VaToFileOffset(address);
}

std::optional<std::uint32_t> ImageAnalysis::TranslateFileOffset(
    std::uint32_t offset) const {
    if (!image) {
        return std::nullopt;
    }
    return image->FileOffsetToRva(offset);
}

bool ImageAnalysis::IsLuaJitGeneratedObject(std::string_view object) {
    return object == "lj_vm_x86.obj" || object == "lj_vm_x64.obj";
}

bool ImageAnalysis::IsInitializerSection(std::string_view name) {
    return name == ".init" || name == ".text$di";
}

bool ImageAnalysis::IsCodeHookSymbol(std::string_view name) {
    return name == "InitCodeHook";
}

bool ImageAnalysis::IsCodeSection(std::string_view name, bool discardable) {
    return discardable || name == ".text" || name == ".init";
}

std::uint32_t ImageAnalysis::HashInstructionWords(
    std::span<const std::uint32_t> words) {
    std::uint32_t hash = 0;
    std::size_t index = 0;
    while (index + 4 <= words.size()) {
        hash = std::rotl(words[index] ^ hash, 1);
        hash = std::rotl(words[index + 1] ^ hash, 2);
        hash = std::rotl(words[index + 2] ^ hash, 3);
        hash = std::rotl(words[index + 3] ^ hash, 4);
        index += 4;
    }
    return hash;
}

void ImageAnalysis::EncryptInstructionData(std::span<std::byte> bytes,
                                           std::uint32_t seed) {
    std::uint32_t state = seed;
    for (std::byte& byte : bytes) {
        state = 1103515245u * state + 12345u;
        byte ^= static_cast<std::byte>(state >> 16);
    }
}

void ImageAnalysis::RemoveSections(std::span<const std::string_view> names) {
    std::erase_if(linkerMap.sections, [names](const MapSection& section) {
        return std::any_of(names.begin(), names.end(),
                           [&section](std::string_view name) {
                               return section.name == name;
                           });
    });
}

void ImageAnalysis::RemoveImportDescriptorSymbols() {
    std::erase_if(linkerMap.symbols, [](const MapSymbol& symbol) {
        return symbol.name.find("IMPORT_DESCRIPTOR") != std::string::npos;
    });
    addressCache.clear();
}

void ImageAnalysis::RewriteLuaJitControlFlow() {
    for (auto& function : functions) {
        if (!IsLuaJitGeneratedObject(function.object)) {
            continue;
        }
        for (auto& instruction : function.instructions) {
            if (instruction.encoding.empty()) {
                continue;
            }
            const std::uint8_t opcode = instruction.encoding.front();
            if (opcode == 0xF2 || opcode == 0xF3 || opcode == 0xEB) {
                instruction.flags |= 4;
            }
        }
    }
}

void ImageAnalysis::RewriteRelativeCalls() {
    for (auto& function : functions) {
        for (auto& instruction : function.instructions) {
            if (instruction.encoding.size() < 5 ||
                instruction.encoding[0] != 0xE8) {
                continue;
            }
            const std::uint32_t next =
                instruction.address +
                static_cast<std::uint32_t>(instruction.encoding.size());
            std::uint32_t absolute = 0;
            std::memcpy(&absolute, instruction.encoding.data() + 1,
                        sizeof(absolute));
            instruction.referencedAddresses.push_back(next + absolute);
        }
    }
}

void ImageAnalysis::ReplaceUntouchedBreakpoints(std::uint8_t value) {
    for (auto& function : functions) {
        for (auto& instruction : function.instructions) {
            if (instruction.encoding.size() == 1 &&
                instruction.encoding.front() == 0xCC) {
                instruction.encoding.front() = value;
            }
        }
    }
}

void ImageAnalysis::EncryptXstrSection(std::uint8_t key) {
    if (!image) {
        return;
    }
    for (const auto& section : linkerMap.sections) {
        if (section.name != ".xstr") {
            continue;
        }
        const auto offset =
            image->RvaToFileOffset(section.start);
        if (!offset) {
            continue;
        }
        auto& bytes = image->Bytes();
        const std::size_t end =
            std::min(bytes.size(),
                     static_cast<std::size_t>(*offset) + section.length);
        for (std::size_t index = *offset; index < end; ++index) {
            bytes[index] ^= static_cast<std::byte>(key);
        }
    }
}

void ImageAnalysis::AssociateFunctionReferences() {
    if (!image) {
        return;
    }
    for (auto& function : functions) {
        function.referencedAddresses.clear();
        for (const auto& instruction : function.instructions) {
            for (std::size_t index = 0;
                 index + sizeof(std::uint32_t) <= instruction.encoding.size();
                 ++index) {
                std::uint32_t candidate = 0;
                std::memcpy(&candidate, instruction.encoding.data() + index,
                            sizeof(candidate));
                if (candidate != 0 &&
                    TranslateAddress(candidate).has_value()) {
                    function.referencedAddresses.push_back(candidate);
                }
            }
        }
        std::sort(function.referencedAddresses.begin(),
                  function.referencedAddresses.end());
        function.referencedAddresses.erase(
            std::unique(function.referencedAddresses.begin(),
                        function.referencedAddresses.end()),
            function.referencedAddresses.end());
    }
}

HookRewriteScope::HookRewriteScope(ImageAnalysis& target,
                                   std::string_view symbol)
    : analysis(target),
      active(ImageAnalysis::IsCodeHookSymbol(symbol)) {}

HookRewriteScope::~HookRewriteScope() = default;

} // namespace devldr
