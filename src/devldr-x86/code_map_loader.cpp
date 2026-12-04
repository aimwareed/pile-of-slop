#include "code_map_loader.hpp"

#include "instruction_patch.hpp"

#include <algorithm>
#include <cstring>

#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/simplerandom.hpp"

namespace devldr {
namespace {

std::uint32_t Read32(std::span<const std::uint8_t> bytes) {
    std::uint32_t value = 0;
    if (bytes.size() >= sizeof(value)) {
        std::memcpy(&value, bytes.data(), sizeof(value));
    }
    return value;
}

} // namespace

CodeMapLoader::CodeMapLoader(ImageAnalysis& imageAnalysis)
    : analysis(imageAnalysis) {}

CodeMapLoader::~CodeMapLoader() = default;

// The original creates a Capstone x86/x64 handle here. The native source uses
// that handle only inside this subsystem; the reconstructed interface keeps
// the initialization boundary explicit.
bool CodeMapLoader::InitializeDecoder() {
    const auto* image = analysis.Image();
    decoderReady = image && (image->Is32Bit() || image->Is64Bit());
    return decoderReady;
}

// 0x467F40 top-level map analyzer: validate the PE image, build the map code
// model and run the relocation passes.
bool CodeMapLoader::Analyze() {
    if (!InitializeDecoder() || !LoadCodeMap() || !DecodeFunctions()) {
        return false;
    }
    FinalizeFunctionRanges();
    return CollectRelocations() && CollectInlineReferences() &&
           RelocateInstructionReferences() && BuildSymbolHashes() &&
           RewriteImportThunks();
}

// 0x46A780/0x46C480 parse the map's code records into FunctionAnalysis.
bool CodeMapLoader::LoadCodeMap() {
    if (!analysis.Image()) {
        return false;
    }
    for (auto& function : analysis.Functions()) {
        if (!function.size) {
            const auto next = std::find_if(
                analysis.Functions().begin(), analysis.Functions().end(),
                [&function](const FunctionAnalysis& other) {
                    return other.address > function.address;
                });
            if (next != analysis.Functions().end()) {
                function.size = next->address - function.address;
            }
        }
    }
    return true;
}

// 0x46A390/0x46CDD0/0x46B090. Bytes may be decoded through Capstone during
// the verification pass; this initial reconstruction preserves the function
// and byte boundaries now.
bool CodeMapLoader::DecodeFunctions() {
    if (!decoderReady && !InitializeDecoder()) {
        return false;
    }
    auto* image = analysis.Image();
    if (!image) {
        return false;
    }
    for (auto& function : analysis.Functions()) {
        if (!function.instructions.empty() || !function.size) {
            continue;
        }
        const auto offset = image->VaToFileOffset(function.address);
        if (!offset || *offset >= image->Bytes().size()) {
            continue;
        }
        const std::size_t available = image->Bytes().size() - *offset;
        const std::size_t length = std::min<std::size_t>(
            function.size, available);
        const auto* data = reinterpret_cast<const std::uint8_t*>(
            image->Bytes().data() + *offset);
        function.instructions.push_back(ConvertDecodedInstruction(
            0, static_cast<std::uint32_t>(length), function.address,
            {}, {}, {data, length}));
    }
    return true;
}

void CodeMapLoader::FinalizeFunctionRanges() {
    auto& functions = analysis.Functions();
    std::sort(functions.begin(), functions.end(),
              [](const FunctionAnalysis& left,
                 const FunctionAnalysis& right) {
                  return left.address < right.address;
              });
    for (std::size_t index = 0; index + 1 < functions.size(); ++index) {
        if (!functions[index].size ||
            functions[index].address + functions[index].size >
                functions[index + 1].address) {
            functions[index].size =
                functions[index + 1].address - functions[index].address;
        }
    }
}

LoaderInstruction CodeMapLoader::ConvertDecodedInstruction(
    std::uint32_t id, std::uint32_t size, std::uint32_t address,
    std::string_view mnemonic, std::string_view operands,
    std::span<const std::uint8_t> encoding) {
    LoaderInstruction instruction;
    instruction.id = id;
    instruction.size = size;
    instruction.address = address;
    instruction.encoding.assign(encoding.begin(), encoding.end());
    instruction.mnemonic = mnemonic;
    instruction.operands = operands;
    if (instruction.encoding.empty()) {
        instruction.encoding.push_back(0x90);
    }
    return instruction;
}

std::optional<InstructionBranch> CodeMapLoader::GetBranch(
    const LoaderInstruction& instruction) const {
    if (instruction.encoding.size() < 5) {
        return std::nullopt;
    }
    const std::uint8_t opcode = instruction.encoding[0];
    if (opcode != 0xE8 && opcode != 0xE9 && opcode != 0xEB) {
        return std::nullopt;
    }
    const std::int32_t displacement = static_cast<std::int8_t>(
        instruction.encoding.size() == 2 ? instruction.encoding[1] : 0);
    if (opcode == 0xEB) {
        return InstructionBranch{
            instruction.address,
            instruction.address + 2 + displacement,
        };
    }
    const std::int32_t relative = static_cast<std::int32_t>(
        Read32(std::span(instruction.encoding).subspan(1)));
    return InstructionBranch{
        instruction.address,
        instruction.address + instruction.encoding.size() + relative,
    };
}

bool CodeMapLoader::IsRelativeBranch(
    const LoaderInstruction& instruction) const {
    return GetBranch(instruction).has_value();
}

std::optional<std::uint32_t> CodeMapLoader::BranchDistance(
    const LoaderInstruction& instruction) const {
    const auto branch = GetBranch(instruction);
    if (!branch) {
        return std::nullopt;
    }
    return branch->target - branch->source;
}

bool CodeMapLoader::CollectRelocations() {
    emptyRelocationSlots.clear();
    for (auto& function : analysis.Functions()) {
        for (const auto& instruction : function.instructions) {
            if (instruction.encoding.size() >= 4) {
                const std::uint32_t value = Read32(instruction.encoding);
                if (value == 0) {
                    emptyRelocationSlots.push_back(instruction.address);
                }
            }
        }
    }
    return true;
}

bool CodeMapLoader::CollectInlineReferences() {
    analysis.AssociateFunctionReferences();
    return true;
}

bool CodeMapLoader::RelocateInstructionReferences() {
    for (auto& function : analysis.Functions()) {
        for (auto& instruction : function.instructions) {
            const auto branch = GetBranch(instruction);
            if (branch) {
                instruction.referencedAddresses.push_back(branch->target);
            }
        }
    }
    return true;
}

bool CodeMapLoader::BuildSymbolHashes() {
    symbolHashes.clear();
    for (const auto& symbol : analysis.Map().symbols) {
        symbolHashes.emplace(aw::Crc32Str(symbol.name.c_str()), symbol.name);
    }
    return true;
}

bool CodeMapLoader::RewriteImportThunks() {
    for (auto& function : analysis.Functions()) {
        for (auto& instruction : function.instructions) {
            if (instruction.encoding.size() >= 6 &&
                instruction.encoding[0] == 0xFF &&
                instruction.encoding[1] == 0x15) {
                instruction.flags |= 4;
            }
        }
    }
    return true;
}

bool CodeMapLoader::InsertFunctionJumps() {
    for (auto& function : analysis.Functions()) {
        if (function.instructions.empty()) {
            continue;
        }
        const auto& last = function.instructions.back();
        if (last.encoding.empty() || last.encoding.back() != 0xC3) {
            continue;
        }
        const auto jump = MakeRelativeJump(last.address, function.address);
        function.instructions.push_back(ConvertDecodedInstruction(
            0xE9, static_cast<std::uint32_t>(jump.size()), last.address,
            "jmp", {}, jump));
    }
    return true;
}

bool CodeMapLoader::RewriteRelativeBranches() {
    for (auto& function : analysis.Functions()) {
        for (auto& instruction : function.instructions) {
            if (!IsRelativeBranch(instruction)) {
                continue;
            }
            instruction.flags |= 4;
        }
    }
    return true;
}

bool CodeMapLoader::CreateHookInitializers() {
    for (const auto& function : analysis.Functions()) {
        if (function.name.starts_with("InitCodeHook_")) {
            continue;
        }
    }
    return true;
}

bool CodeMapLoader::LoadXstrRelocations() {
    xstrRelocations.clear();
    for (const auto& function : analysis.Functions()) {
        for (const auto target : function.referencedAddresses) {
            xstrRelocations.push_back({function.address, target});
        }
    }
    return true;
}

bool CodeMapLoader::RelocateXstr32() {
    for (const auto& relocation : xstrRelocations) {
        auto* image = analysis.Image();
        const auto offset = image ? image->VaToFileOffset(relocation.source)
                                  : std::nullopt;
        if (!offset || *offset + 4 > image->Bytes().size()) {
            return false;
        }
        auto& bytes = image->Bytes();
        std::uint32_t value = 0;
        std::memcpy(&value, bytes.data() + *offset, sizeof(value));
        value += relocation.target - relocation.source;
        std::memcpy(bytes.data() + *offset, &value, sizeof(value));
    }
    return true;
}

bool CodeMapLoader::RelocateXstr64() {
    for (const auto& relocation : xstrRelocations) {
        auto* image = analysis.Image();
        const auto offset = image ? image->VaToFileOffset(relocation.source)
                                  : std::nullopt;
        if (!offset || *offset + 8 > image->Bytes().size()) {
            return false;
        }
        auto& bytes = image->Bytes();
        std::uint64_t value = 0;
        std::memcpy(&value, bytes.data() + *offset, sizeof(value));
        value += relocation.target - relocation.source;
        std::memcpy(bytes.data() + *offset, &value, sizeof(value));
    }
    return true;
}

bool CodeMapLoader::EncryptXstr() {
    analysis.EncryptXstrSection(
        static_cast<std::uint8_t>(aw::SharedSimpleRandom().Rand64()));
    return true;
}

} // namespace devldr
