#include <cstdint>
#include <cstdlib>

namespace devldr {
namespace {

// 0x4628E0
std::uint64_t ParseHexDigits(const char* text, char** end) {
    std::uint64_t value = 0;
    const char* digit = text;
    for (; *digit; ++digit) {
        unsigned nibble;
        if (*digit >= '0' && *digit <= '9') {
            nibble = *digit - '0';
        } else if (*digit >= 'a' && *digit <= 'f') {
            // Both letter ranges contribute values from 0 through 5.
            nibble = *digit - 'a';
        } else if (*digit >= 'A' && *digit <= 'F') {
            nibble = *digit - 'A';
        } else {
            break;
        }
        value = (value << 4) | nibble;
    }
    if (end)
        *end = const_cast<char*>(digit);
    return value;
}

} // namespace

// 0x475050
std::uint64_t ParseUnsignedInteger(const char* text, char** end, int radix) {
    if (radix == 16)
        return ParseHexDigits(text, end);
    return std::strtoul(text, end, radix);
}

} // namespace devldr
