#include "lib_mem.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/findpattern.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-core-x86/string.hpp"

namespace aw::lua {

void LibMem::GetModuleBase(State& state) {
    if (state.GetArgCount() < 1) return;
    const auto name = state.Get<std::string>(1);
    if (name.empty()) return;

    const auto base = aw::GetModuleBase(Crc32Str(name.c_str()), false, false);
    if (base) state.Push(base);
}

void LibMem::GetModuleSection(State& state) {
    if (state.GetArgCount() < 2) return;
    const auto base = static_cast<unsigned int>(state.GetInteger(1));
    if (!base) return;
    const auto name = state.Get<std::string>(2);
    if (name.empty()) return;

    unsigned int start = 0;
    unsigned int size = 0;
    aw::GetModuleSection(base, Crc32Str(name.c_str()), &start, &size, false);

    if (start) {
        state.Push(start);
        state.Push(size);
    }
}

LibMem::PatternText LibMem::DecodePatternText(const std::string& text) {
    PatternText result;
    for (std::size_t i = 0; i < text.size();) {
        const char first = text[i++];
        if (first == ' ') continue;

        // For a final unpaired character, the original reads the string terminator.
        const char second = text[i++];
        if (first == '?' && second == '?') {
            result.mask.push_back(0);
            result.bytes.push_back(0);
        } else {
            result.mask.push_back(0xff);
            const auto high = HexToNibble(first);
            result.bytes.push_back(static_cast<unsigned char>((high << 4) | HexToNibble(second)));
        }
    }
    return result;
}

void LibMem::FindPattern(State& state) {
    if (state.GetArgCount() < 2) return;
    const auto moduleName = state.Get<std::string>(1);
    const auto patternText = state.Get<std::string>(2);

    const auto moduleBase = aw::GetModuleBase(Crc32Str(moduleName.c_str()), false, false);
    if (!moduleBase) return;

    ProcessModuleInfo info;
    if (!info.InitFromBase(moduleBase, false)) return;

    const auto pattern = DecodePatternText(patternText);
    const auto address = aw::FindPattern(info.textStart, info.textSize,
        pattern.bytes.data(), pattern.mask.data(),
        static_cast<unsigned int>(pattern.bytes.size()), false);
    if (address) state.Push(address);
}

void LibMem::FindPatternEx(State& state) {
    if (state.GetArgCount() < 4) return;
    const auto start = static_cast<unsigned int>(state.GetInteger(1));
    const auto size = static_cast<unsigned int>(state.GetInteger(2));
    if (!start || !size) return;

    const auto patternText = state.Get<std::string>(3);
    const auto maskText = state.Get<std::string>(4);
    if (patternText.empty() || maskText.empty()) return;

    const std::vector<unsigned char> pattern(patternText.begin(), patternText.end());
    const std::vector<unsigned char> mask(maskText.begin(), maskText.end());
    const auto address = aw::FindPattern(start, size, pattern.data(), mask.data(),
        static_cast<unsigned int>(pattern.size()), false);
    if (address) state.Push(address);
}

void LibMem::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("mem");
    AddCFunction("GetModuleBase", BindThunk<&LibMem::GetModuleBase>);
    AddCFunction("GetModuleSection", BindThunk<&LibMem::GetModuleSection>);
    AddCFunction("FindPattern", BindThunk<&LibMem::FindPattern>);
    AddCFunction("FindPatternEx", BindThunk<&LibMem::FindPatternEx>);
    EndTable();
}
} // namespace aw::lua
