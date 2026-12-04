#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

namespace devldr {

enum class PEFormat {
    PE32,
    PE32Plus,
};

// Owns the file image and the section-aligned image produced by the DevLdr
// loaders at 0x40C1D0 (PE32) and 0x40C7A0 (PE32+). Keeping the raw bytes alive
// is required because the mapped image contains pointers into section data.
class PEImage {
public:
    static PEImage Load(std::wstring_view path, PEFormat format);

    explicit operator bool() const { return loaded; }
    bool Loaded() const { return loaded; }

    const std::vector<std::byte>& FileBytes() const { return fileBytes; }
    const std::vector<std::byte>& ImageBytes() const { return imageBytes; }
    std::vector<std::byte>& ImageBytes() { return imageBytes; }

    std::uint32_t ImageBase() const { return imageBase; }
    std::uint32_t EntryPoint() const { return entryPoint; }
    std::uint32_t Error() const { return error; }

private:
    bool loaded = false;
    DWORD error = 0;
    std::vector<std::byte> fileBytes;
    std::vector<std::byte> imageBytes;
    std::uint32_t imageBase = 0;
    std::uint32_t entryPoint = 0;
};

} // namespace devldr
