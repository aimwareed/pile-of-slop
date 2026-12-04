#include "instruction_patch.hpp"

#include <algorithm>
#include <cstring>

namespace devldr {
namespace {

void Append32(std::vector<std::uint8_t>& output, std::uint32_t value) {
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(&value);
    output.insert(output.end(), bytes, bytes + sizeof(value));
}

} // namespace

std::vector<std::uint8_t> MakeRelativeJump(std::uint32_t instructionAddress,
                                           std::uint32_t target) {
    std::vector<std::uint8_t> patch;
    patch.reserve(5);
    patch.push_back(0xE9);
    Append32(patch, target - instructionAddress - 5);
    return patch;
}

std::vector<std::uint8_t> MakePointerThunk(std::uint32_t source,
                                           std::uint32_t target,
                                           bool longAddressing) {
    std::vector<std::uint8_t> patch;
    if (!longAddressing) {
        patch = {
            0x68, 0, 0, 0, 0,       // push target
            0x81, 0x34, 0x24, 0, 0, 0, 0, // xor dword ptr [esp], 0
            0x68, 0, 0, 0, 0,       // push source
            0x81, 0x34, 0x24, 0, 0, 0, 0,
            0xC3,                   // ret
        };
        std::memcpy(patch.data() + 1, &target, sizeof(target));
        std::memcpy(patch.data() + 13, &source, sizeof(source));
    } else {
        patch = {
            0x68, 0, 0, 0, 0,       // push target
            0x81, 0x34, 0x24, 0, 0, 0, 0,
            0x81, 0x74, 0x24, 0x04, 0, 0, 0, 0,
            0x68, 0, 0, 0, 0,       // push source
            0x81, 0x34, 0x24, 0, 0, 0, 0,
            0x81, 0x74, 0x24, 0x04, 0, 0, 0, 0,
            0xC3,
        };
        std::memcpy(patch.data() + 1, &target, sizeof(target));
        std::memcpy(patch.data() + 21, &source, sizeof(source));
    }
    return patch;
}

void AssignEncoding(LoaderInstruction& instruction,
                    const std::uint8_t* first, const std::uint8_t* last) {
    if (!first || last < first) {
        instruction.encoding.clear();
        return;
    }
    instruction.encoding.assign(first, last);
    instruction.size =
        static_cast<std::uint32_t>(instruction.encoding.size());
}

void FlattenInstructionBytes(std::vector<LoaderInstruction>& instructions,
                             std::vector<std::uint8_t>& output) {
    for (auto& instruction : instructions) {
        instruction.fileOffset =
            static_cast<std::uint32_t>(output.size());
        if (instruction.id != 494) {
            output.insert(output.end(), instruction.encoding.begin(),
                          instruction.encoding.end());
        }
    }
}

} // namespace devldr
