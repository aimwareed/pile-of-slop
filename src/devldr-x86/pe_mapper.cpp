#include "pe_mapper.hpp"

#include <cstring>
#include <vector>

#include "../aw-core-x86/crc32.hpp"

namespace devldr {
namespace {

struct ExportView {
    const std::byte* base = nullptr;
    std::size_t size = 0;
    std::uint32_t exportRva = 0;
    std::uint32_t exportSize = 0;
    const IMAGE_EXPORT_DIRECTORY* directory = nullptr;
};

std::optional<ExportView> GetExports(PEImage& image) {
    auto& bytes = image.ImageBytes();
    if (bytes.size() < sizeof(IMAGE_DOS_HEADER)) {
        return std::nullopt;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
    if (dos->e_lfanew <= 0 ||
        static_cast<std::size_t>(dos->e_lfanew) >
            bytes.size() - sizeof(IMAGE_NT_HEADERS32)) {
        return std::nullopt;
    }
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(
        bytes.data() + dos->e_lfanew);
    const bool pe32 = nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC;
    const auto& dir =
        pe32 ? nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT]
             : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                   ->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    if (!dir.VirtualAddress || dir.Size < sizeof(IMAGE_EXPORT_DIRECTORY) ||
        dir.VirtualAddress >= bytes.size() ||
        dir.Size > bytes.size() - dir.VirtualAddress) {
        return std::nullopt;
    }
    return ExportView{
        bytes.data(),
        bytes.size(),
        dir.VirtualAddress,
        dir.Size,
        reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(
            bytes.data() + dir.VirtualAddress),
    };
}

const char* NameAt(const ExportView& view, std::uint32_t rva) {
    return rva < view.size
               ? reinterpret_cast<const char*>(view.base + rva)
               : nullptr;
}

std::uintptr_t ExportIndex(PEImage& image, const ExportView& view,
                           std::size_t index) {
    const auto* functions = reinterpret_cast<const std::uint32_t*>(
        view.base + view.directory->AddressOfFunctions);
    return image.ImageBase() + functions[index];
}

std::optional<std::size_t> FindExportIndex(
    PEImage& image, const ExportView& view, const char* name) {
    const auto* names = reinterpret_cast<const std::uint32_t*>(
        view.base + view.directory->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const std::uint16_t*>(
        view.base + view.directory->AddressOfNameOrdinals);
    for (DWORD index = 0; index < view.directory->NumberOfNames; ++index) {
        const char* candidate = NameAt(view, names[index]);
        if (candidate && std::strcmp(candidate, name) == 0) {
            return ordinals[index];
        }
    }
    return std::nullopt;
}

std::optional<std::size_t> FindExportIndex(
    PEImage& image, const ExportView& view, std::uint32_t nameHash) {
    (void)image;
    const auto* names = reinterpret_cast<const std::uint32_t*>(
        view.base + view.directory->AddressOfNames);
    const auto* ordinals = reinterpret_cast<const std::uint16_t*>(
        view.base + view.directory->AddressOfNameOrdinals);
    for (DWORD index = 0; index < view.directory->NumberOfNames; ++index) {
        const char* candidate = NameAt(view, names[index]);
        if (candidate && aw::Crc32Str(candidate) == nameHash) {
            return ordinals[index];
        }
    }
    return std::nullopt;
}

std::optional<std::string_view> ForwarderAt(PEImage& image,
                                            const ExportView& view,
                                            std::size_t index) {
    const auto* functions = reinterpret_cast<const std::uint32_t*>(
        view.base + view.directory->AddressOfFunctions);
    const std::uint32_t rva = functions[index];
    if (rva < view.exportRva || rva >= view.exportRva + view.exportSize) {
        return std::nullopt;
    }
    const char* text = reinterpret_cast<const char*>(view.base + rva);
    return std::string_view(text);
}

} // namespace

std::uintptr_t ResolveExportByName(PEImage& image, const char* name) {
    const auto view = GetExports(image);
    if (!view) {
        return 0;
    }
    const auto index = FindExportIndex(image, *view, name);
    return index ? ExportIndex(image, *view, *index) : 0;
}

std::uintptr_t ResolveExportByHash(PEImage& image, std::uint32_t nameHash) {
    const auto view = GetExports(image);
    if (!view) {
        return 0;
    }
    const auto index = FindExportIndex(image, *view, nameHash);
    return index ? ExportIndex(image, *view, *index) : 0;
}

// 0x40CA50/0x40FD00. Exported loader entry points contain small mov/jmp
// stubs; return the immediate target when the expected opcode shape matches.
std::uintptr_t ResolveExportStubByHash(PEImage& image,
                                       std::uint32_t nameHash,
                                       bool pe32Plus) {
    const auto exports = GetExports(image);
    if (!exports) {
        return 0;
    }
    const auto index = FindExportIndex(image, *exports, nameHash);
    if (!index) {
        return 0;
    }
    const auto* functions = reinterpret_cast<const std::uint32_t*>(
        exports->base + exports->directory->AddressOfFunctions);
    const std::uint32_t rva = functions[*index];
    if (rva >= image.ImageBytes().size()) {
        return 0;
    }
    const auto* code = image.ImageBytes().data() + rva;
    if (pe32Plus) {
        if (code[0] != std::byte(0xFF) || code[1] != std::byte(0x25) ||
            image.ImageBytes().size() - rva < 14) {
            return 0;
        }
        std::uint64_t target = 0;
        std::memcpy(&target, code + 6, sizeof(target));
        return static_cast<std::uintptr_t>(target);
    }
    if (code[0] == std::byte(0xB8) && image.ImageBytes().size() - rva >= 6 &&
        (code[5] == std::byte(0xFF) || code[5] == std::byte(0xC3) || code[5] == std::byte(0xE9))) {
        std::uint32_t target = 0;
        std::memcpy(&target, code + 1, sizeof(target));
        return target;
    }
    return 0;
}

std::optional<std::string_view> FindForwarderByName(PEImage& image,
                                                    const char* name) {
    const auto view = GetExports(image);
    if (!view) {
        return std::nullopt;
    }
    const auto index = FindExportIndex(image, *view, name);
    return index ? ForwarderAt(image, *view, *index) : std::nullopt;
}

std::optional<std::string_view> FindForwarderByHash(PEImage& image,
                                                    std::uint32_t nameHash) {
    const auto view = GetExports(image);
    if (!view) {
        return std::nullopt;
    }
    const auto index = FindExportIndex(image, *view, nameHash);
    return index ? ForwarderAt(image, *view, *index) : std::nullopt;
}

bool ApplyImageBaseRelocations(PEImage& image, std::uintptr_t newBase) {
    auto& bytes = image.ImageBytes();
    if (bytes.size() < sizeof(IMAGE_DOS_HEADER)) {
        return false;
    }
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(bytes.data());
    const auto* nt =
        reinterpret_cast<const IMAGE_NT_HEADERS32*>(bytes.data() + dos->e_lfanew);
    const bool pe32 = nt->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR32_MAGIC;
    const auto& relocation =
        pe32 ? nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC]
             : reinterpret_cast<const IMAGE_NT_HEADERS64*>(nt)
                   ->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    if (!relocation.VirtualAddress || !relocation.Size) {
        return true;
    }
    if (relocation.VirtualAddress >= bytes.size() ||
        relocation.Size > bytes.size() - relocation.VirtualAddress) {
        return false;
    }

    const std::int64_t delta =
        static_cast<std::int64_t>(newBase) - image.ImageBase();
    std::size_t offset = relocation.VirtualAddress;
    const std::size_t end = relocation.VirtualAddress + relocation.Size;
    while (offset + sizeof(IMAGE_BASE_RELOCATION) <= end) {
        const auto* block =
            reinterpret_cast<const IMAGE_BASE_RELOCATION*>(bytes.data() + offset);
        if (block->SizeOfBlock < sizeof(*block) ||
            block->SizeOfBlock > end - offset) {
            return false;
        }
        const auto* entries = reinterpret_cast<const WORD*>(block + 1);
        const std::size_t count =
            (block->SizeOfBlock - sizeof(*block)) / sizeof(WORD);
        for (std::size_t index = 0; index < count; ++index) {
            const WORD type = entries[index] >> 12;
            const std::size_t target =
                block->VirtualAddress + (entries[index] & 0x0FFFu);
            if (type == IMAGE_REL_BASED_HIGHLOW &&
                target + sizeof(std::uint32_t) <= bytes.size()) {
                auto value = *reinterpret_cast<const std::uint32_t*>(
                    bytes.data() + target);
                value += static_cast<std::uint32_t>(delta);
                std::memcpy(bytes.data() + target, &value, sizeof(value));
            } else if (type == IMAGE_REL_BASED_DIR64 &&
                       target + sizeof(std::uint64_t) <= bytes.size()) {
                auto value = *reinterpret_cast<const std::uint64_t*>(
                    bytes.data() + target);
                value += static_cast<std::uint64_t>(delta);
                std::memcpy(bytes.data() + target, &value, sizeof(value));
            }
        }
        offset += block->SizeOfBlock;
    }
    return true;
}

} // namespace devldr
