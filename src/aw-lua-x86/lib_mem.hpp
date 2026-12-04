#pragma once
#include "library.hpp"
#include <cstdint>
#include <vector>

namespace aw::lua {
class LibMem : public Library<LibMem> {
public:
    void Init(Context* owner) override;
protected:
    void GetModuleBase(State&);
    void GetModuleSection(State&);
    void FindPattern(State&);
    void FindPatternEx(State&);
private:
    struct PatternText {
        std::vector<unsigned char> bytes, mask;
    };
    // Inlined text conversion in FindPattern at RVA 0x101b6a.
    static PatternText DecodePatternText(const std::string& text);
    // The destructor frees a vector at offset 40 with four-byte elements.
    // Their meaning is unknown.
    std::vector<std::uint32_t> entries;
};
#if defined(_WIN32) && !defined(_WIN64) && (!defined(_ITERATOR_DEBUG_LEVEL) || _ITERATOR_DEBUG_LEVEL == 0)
static_assert(sizeof(LibMem) == 52);
#endif
} // namespace aw::lua
