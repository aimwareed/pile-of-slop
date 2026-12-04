#pragma once

#include "image_analysis.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace devldr {

struct InstructionBranch {
    std::uint32_t source = 0;
    std::uint32_t target = 0;
};

// Reconstruction of the map/disassembly pipeline at 0x46A010-0x474EC0.
// Capstone owns instruction decoding; this class preserves the surrounding
// first-party map indexing, relocation classification and code-hook rewrite
// passes with owned C++ state.
class CodeMapLoader {
public:
    explicit CodeMapLoader(ImageAnalysis& analysis);
    ~CodeMapLoader();

    // 0x46A690/0x46A780/0x46B090/0x46CDD0.
    bool InitializeDecoder();
    bool Analyze();
    bool LoadCodeMap();
    bool DecodeFunctions();
    void FinalizeFunctionRanges();

    // 0x46D840/0x46DA80/0x46DAD0/0x46DBC0.
    LoaderInstruction ConvertDecodedInstruction(
        std::uint32_t id, std::uint32_t size, std::uint32_t address,
        std::string_view mnemonic, std::string_view operands,
        std::span<const std::uint8_t> encoding);
    std::optional<InstructionBranch> GetBranch(
        const LoaderInstruction& instruction) const;
    bool IsRelativeBranch(const LoaderInstruction& instruction) const;
    std::optional<std::uint32_t> BranchDistance(
        const LoaderInstruction& instruction) const;

    // 0x46E7B0/0x46E9E0/0x46EB90/0x46EE50.
    bool CollectRelocations();
    bool CollectInlineReferences();
    bool RelocateInstructionReferences();

    // 0x46F4F0/0x46F6A0/0x46FAB0/0x46FB70.
    bool BuildSymbolHashes();
    bool RewriteImportThunks();

    // 0x471D10/0x471F10 and 0x473080/0x473870.
    bool InsertFunctionJumps();
    bool RewriteRelativeBranches();
    bool CreateHookInitializers();

    // 0x474440-0x474EC0.
    bool LoadXstrRelocations();
    bool RelocateXstr32();
    bool RelocateXstr64();
    bool EncryptXstr();

private:
    ImageAnalysis& analysis;
    bool decoderReady = false;
    std::unordered_map<std::uint32_t, std::string> symbolHashes;
    std::vector<std::uint32_t> emptyRelocationSlots;
    std::vector<InstructionBranch> xstrRelocations;
};

} // namespace devldr
