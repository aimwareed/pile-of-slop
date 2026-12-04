#include "pe_image.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace devldr {
namespace {

template<typename T>
const T* At(const std::vector<std::byte>& bytes, std::size_t offset) {
    if (offset > bytes.size() || sizeof(T) > bytes.size() - offset) {
        return nullptr;
    }
    return reinterpret_cast<const T*>(bytes.data() + offset);
}

bool ValidateRange(std::size_t offset, std::size_t size, std::size_t end) {
    return offset <= end && size <= end - offset;
}

} // namespace

// The error values are the Win32 status codes stored by the original loaders.
PEImage PEImage::Load(std::wstring_view path, PEFormat format) {
    PEImage result;
    const HANDLE file = CreateFileW(path.data(), GENERIC_READ,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                    nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return result;
    }

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart < 0 ||
        static_cast<unsigned long long>(size.QuadPart) >
            std::numeric_limits<std::size_t>::max()) {
        CloseHandle(file);
        return result;
    }

    result.fileBytes.resize(static_cast<std::size_t>(size.QuadPart));
    DWORD bytesRead = 0;
    const bool read = ReadFile(file, result.fileBytes.data(),
                               static_cast<DWORD>(result.fileBytes.size()), &bytesRead, nullptr);
    CloseHandle(file);
    if (!read) {
        result.fileBytes.clear();
        return result;
    }

    const auto* dos = At<IMAGE_DOS_HEADER>(result.fileBytes, 0);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE) {
        result.error = 193; // ERROR_BAD_EXE_FORMAT
        return result;
    }

    const std::size_t ntOffset = static_cast<std::size_t>(dos->e_lfanew);
    const auto* nt = At<IMAGE_NT_HEADERS32>(result.fileBytes, ntOffset);
    if (!nt || nt->Signature != IMAGE_NT_SIGNATURE) {
        result.error = 191; // ERROR_BAD_EXE_FORMAT
        return result;
    }

    const WORD expectedMagic =
        format == PEFormat::PE32 ? IMAGE_NT_OPTIONAL_HDR32_MAGIC : IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    if (nt->OptionalHeader.Magic != expectedMagic) {
        result.error = 216; // ERROR_EXE_MACHINE_TYPE_MISMATCH
        return result;
    }

    const std::size_t optionalHeaderOffset =
        ntOffset + offsetof(IMAGE_NT_HEADERS32, OptionalHeader);
    const auto* optional32 =
        At<IMAGE_OPTIONAL_HEADER32>(result.fileBytes, optionalHeaderOffset);
    const auto* optional64 =
        At<IMAGE_OPTIONAL_HEADER64>(result.fileBytes, optionalHeaderOffset);
    const DWORD imageSize =
        format == PEFormat::PE32 ? optional32->SizeOfImage : optional64->SizeOfImage;
    const DWORD headerSize =
        format == PEFormat::PE32 ? optional32->SizeOfHeaders : optional64->SizeOfHeaders;

    result.imageBytes.assign(imageSize, std::byte{});
    const std::size_t copySize =
        std::min<std::size_t>(headerSize, std::min(result.imageBytes.size(), result.fileBytes.size()));
    std::memcpy(result.imageBytes.data(), result.fileBytes.data(), copySize);

    const std::size_t sectionOffset =
        optionalHeaderOffset + nt->FileHeader.SizeOfOptionalHeader;
    const auto* sections = At<IMAGE_SECTION_HEADER>(result.fileBytes, sectionOffset);
    if (nt->FileHeader.NumberOfSections != 0 &&
        (!sections || !ValidateRange(sectionOffset, nt->FileHeader.NumberOfSections * sizeof(*sections),
                                     result.fileBytes.size()))) {
        result.imageBytes.clear();
        result.error = 11; // ERROR_BAD_FORMAT
        return result;
    }
    for (WORD index = 0; index < nt->FileHeader.NumberOfSections; ++index) {
        const auto& section = sections[index];
        if (section.VirtualAddress >= result.imageBytes.size() ||
            section.SizeOfRawData > result.imageBytes.size() - section.VirtualAddress ||
            section.PointerToRawData > result.fileBytes.size() ||
            section.SizeOfRawData > result.fileBytes.size() - section.PointerToRawData) {
            result.imageBytes.clear();
            result.error = 11;
            return result;
        }
        std::memcpy(result.imageBytes.data() + section.VirtualAddress,
                    result.fileBytes.data() + section.PointerToRawData,
                    section.SizeOfRawData);
    }

    const auto* mappedDos = At<IMAGE_DOS_HEADER>(result.imageBytes, 0);
    const auto* mappedNt =
        mappedDos ? At<IMAGE_NT_HEADERS32>(result.imageBytes, static_cast<std::size_t>(mappedDos->e_lfanew))
                  : nullptr;
    if (!mappedNt) {
        result.imageBytes.clear();
        result.error = 11;
        return result;
    }

    result.imageBase = format == PEFormat::PE32 ? mappedNt->OptionalHeader.ImageBase
                                                : reinterpret_cast<const IMAGE_NT_HEADERS64*>(mappedNt)
                                                      ->OptionalHeader.ImageBase;
    result.entryPoint = format == PEFormat::PE32
                            ? mappedNt->OptionalHeader.AddressOfEntryPoint
                            : reinterpret_cast<const IMAGE_NT_HEADERS64*>(mappedNt)
                                  ->OptionalHeader.AddressOfEntryPoint;
    result.loaded = true;
    return result;
}

} // namespace devldr
