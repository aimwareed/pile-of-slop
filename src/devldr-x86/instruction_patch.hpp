#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace devldr {

// The 84-byte instruction wrapper allocated by 0x46A390. Field offsets are
// retained in comments because the original vector capacities and helper
// routines operate on this exact representation.
struct LoaderInstruction {
    std::uint32_t id = 0;          // +0
    std::uint32_t size = 0;        // +4
    std::uint32_t fileOffset = 0;  // +8
    std::uint32_t address = 0;     // +12
    std::uint16_t flags = 0;       // +16
    std::vector<std::uint8_t> encoding; // +20
    std::string mnemonic;               // +32
    std::string operands;               // +56
    std::unique_ptr<std::uint8_t[]> detail; // +80
};

// static_assert(sizeof(LoaderInstruction) == 84);

// 0x46DCA0 emits an E9 rel32 jump. InstructionAddress is the address of the
// first emitted byte and target is the destination address.
std::vector<std::uint8_t> MakeRelativeJump(std::uint32_t instructionAddress,
                                           std::uint32_t target);

// 0x46DCE0 emits the two x86 pointer-load/jump forms used by the code-hook
// path. The 64-bit form is selected when the original instruction flags have
// bit 2 set.
std::vector<std::uint8_t> MakePointerThunk(std::uint32_t source,
                                           std::uint32_t target,
                                           bool longAddressing);

// 0x46DC00 replaces the encoding vector with a caller-supplied byte range.
void AssignEncoding(LoaderInstruction& instruction,
                    const std::uint8_t* first, const std::uint8_t* last);

// 0x46B5A0/0x46B880 append instruction bytes to a flat relocation image and
// record each instruction's resulting file offset.
void FlattenInstructionBytes(std::vector<LoaderInstruction>& instructions,
                             std::vector<std::uint8_t>& output);

} // namespace devldr
