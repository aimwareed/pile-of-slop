#pragma once

#include "pe_image.hpp"

#include <cstdint>
#include <optional>
#include <string_view>

namespace devldr {

// Export lookup shared by the PE32/PE32+ mapper paths. The original maintains
// separate 32-bit and 64-bit object layouts, but both walk the same export
// directory arrays reconstructed here.
std::uintptr_t ResolveExportByName(PEImage& image, const char* name);
std::uintptr_t ResolveExportByHash(PEImage& image, std::uint32_t nameHash);
std::uintptr_t ResolveExportStubByHash(PEImage& image,
                                       std::uint32_t nameHash,
                                       bool pe32Plus);

std::optional<std::string_view> FindForwarderByName(PEImage& image,
                                                    const char* name);
std::optional<std::string_view> FindForwarderByHash(PEImage& image,
                                                    std::uint32_t nameHash);

// 0x40C700 and 0x40CD20. Apply the image base delta to HIGHLOW or DIR64
// relocation blocks respectively.
bool ApplyImageBaseRelocations(PEImage& image, std::uintptr_t newBase);

} // namespace devldr
