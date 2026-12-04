#pragma once

#include "instruction_patch.hpp"
#include "linker_map.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace devldr {

struct FunctionAnalysis {
    std::uint32_t address = 0;
    std::uint32_t size = 0;
    std::string name;
    std::string object;
    std::vector<LoaderInstruction> instructions;
    std::vector<std::uint32_t> referencedAddresses;
};

// Reconstructed state behind the map/disassembly helpers at 0x46C480-0x46FD90.
// The original stores several hash maps and instruction vectors inline; this
// class exposes the same operations through named owners while retaining all
// recovered image/symbol evidence.
class ImageAnalysis {
public:
    bool Load(const wchar_t* imagePath, const wchar_t* mapPath);
    bool Load(std::vector<std::byte> imageBytes, LinkerMap linkerMap);

    const CoffImage* Image() const { return image ? &*image : nullptr; }
    CoffImage* Image() { return image ? &*image : nullptr; }
    const LinkerMap& Map() const { return linkerMap; }
    const std::vector<FunctionAnalysis>& Functions() const { return functions; }
    std::vector<FunctionAnalysis>& Functions() { return functions; }

    FunctionAnalysis* FindFunctionByAddress(std::uint32_t address,
                                            bool cacheResult = false);
    std::optional<std::uint32_t> TranslateAddress(
        std::uint32_t address) const;
    std::optional<std::uint32_t> TranslateFileOffset(
        std::uint32_t offset) const;

    // 0x46C180/0x46C330 identify generated LuaJIT VM object symbols.
    static bool IsLuaJitGeneratedObject(std::string_view object);
    static bool IsInitializerSection(std::string_view name);
    static bool IsCodeHookSymbol(std::string_view name);
    static bool IsCodeSection(std::string_view name, bool discardable);
    static std::uint32_t HashInstructionWords(
        std::span<const std::uint32_t> words);
    static void EncryptInstructionData(std::span<std::byte> bytes,
                                       std::uint32_t seed);

    // 0x472720/0x4727D0 and 0x46FC80 remove map sections/symbols that are not
    // retained by the final mapped image.
    void RemoveSections(std::span<const std::string_view> names);
    void RemoveImportDescriptorSymbols();

    // 0x472340/0x472470/0x472550 rewrite relative branches and call thunks in
    // LuaJIT-generated ranges before the final image is written.
    void RewriteLuaJitControlFlow();
    void RewriteRelativeCalls();

    // 0x4722C0 fills untouched breakpoint bytes and 0x4725F0 XOR-obfuscates
    // the .xstr section.
    void ReplaceUntouchedBreakpoints(std::uint8_t value);
    void EncryptXstrSection(std::uint8_t key);

    // 0x46FAB0/0x46FB70 and 0x46FD90 associate call targets after section
    // relocation. The original uses Capstone operand details; this pass keeps
    // the recovered address edges and marks them for the disassembly pass.
    void AssociateFunctionReferences();

    // 0x46FC80 drops import-descriptor pseudo symbols after the import thunk
    // rewrite so later lookups cannot resolve to the descriptor itself.
private:
    std::optional<CoffImage> image;
    LinkerMap linkerMap;
    std::vector<FunctionAnalysis> functions;
    mutable std::unordered_map<std::uint32_t, std::size_t> addressCache;
};

// 0x473020/0x473070/0x472F80 temporarily revoke relocation caching while an
// InitCodeHook symbol is rewritten, then restore the previous state.
class HookRewriteScope {
public:
    HookRewriteScope(ImageAnalysis& analysis, std::string_view symbol);
    ~HookRewriteScope();
    HookRewriteScope(const HookRewriteScope&) = delete;
    HookRewriteScope& operator=(const HookRewriteScope&) = delete;

    bool Active() const { return active; }

private:
    ImageAnalysis& analysis;
    bool active = false;
};

} // namespace devldr
