#include "findpattern.hpp"
#include "crc32.hpp"
#include "errorhandler.hpp"

#include <cstdint>

namespace aw {

#pragma optimize("", on)
unsigned int FindPattern(unsigned int start, unsigned int size, unsigned int targetCrc32, unsigned int bitmask, bool required) {
    unsigned char byteMask[32]{};
    for (int i = 0; i < 32; ++i) {
        byteMask[i] = (bitmask & (1u << i)) ? 0xFFu : 0x00u;
    }

    const unsigned int end = start + size - 32;
    for (unsigned int cur = start; cur <= end; ++cur) {
        unsigned char masked[32]{};
        const auto* src = reinterpret_cast<const unsigned char*>(static_cast<uintptr_t>(cur));
        for (int i = 0; i < 32; ++i) {
            masked[i] = src[i] & byteMask[i];
        }
        if (Crc32(masked, 32) == targetCrc32) {
            return cur;
        }
    }

    if (required) {
        ErrorHandler("Generic");
    }
    return 0;
}

unsigned int FindPattern(unsigned int start, unsigned int size, const unsigned char* pattern, const unsigned char* mask, unsigned int length, bool required) {
    const unsigned int end = start + size - length;
    for (unsigned int cur = start; cur <= end; ++cur) {
        const auto* src = reinterpret_cast<const unsigned char*>(static_cast<uintptr_t>(cur));
        unsigned int i = 0;
        for (; i < length; ++i) {
            if ((src[i] & mask[i]) != pattern[i]) {
                break;
            }
        }
        if (i == length) {
            return cur;
        }
    }

    if (required) {
        ErrorHandler("Generic");
    }
    return 0;
}
#pragma optimize("", off)

unsigned int FindPattern(unsigned int start, unsigned int size, std::initializer_list<unsigned char> pattern, std::initializer_list<unsigned char> mask, bool required) {
    return FindPattern(start, size, pattern.begin(), mask.begin(), static_cast<unsigned int>(pattern.size()), required);
}

} // namespace aw
