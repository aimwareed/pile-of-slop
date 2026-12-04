#include "crc32.hpp"
#include "string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winternl.h>
#include <cstring>

namespace aw {

uint32_t Crc32(const void* data, unsigned int length) {
    const auto* bytes = static_cast<const uint8_t*>(data);
    uint32_t crc = 0xFFFFFFFFu;

    while (length >= 8) {
        uint32_t lo, hi;
        std::memcpy(&lo, bytes, sizeof(lo));
        std::memcpy(&hi, bytes + 4, sizeof(hi));
        lo ^= crc;
        crc = g_crc32Table[7][lo & 0xFFu]
            ^ g_crc32Table[6][(lo >> 8) & 0xFFu]
            ^ g_crc32Table[5][(lo >> 16) & 0xFFu]
            ^ g_crc32Table[4][(lo >> 24) & 0xFFu]
            ^ g_crc32Table[3][hi & 0xFFu]
            ^ g_crc32Table[2][(hi >> 8) & 0xFFu]
            ^ g_crc32Table[1][(hi >> 16) & 0xFFu]
            ^ g_crc32Table[0][(hi >> 24) & 0xFFu];
        bytes += 8;
        length -= 8;
    }

    if (length >= 4) {
        uint32_t v;
        std::memcpy(&v, bytes, sizeof(v));
        v ^= crc;
        crc = g_crc32Table[3][v & 0xFFu]
            ^ g_crc32Table[2][(v >> 8) & 0xFFu]
            ^ g_crc32Table[1][(v >> 16) & 0xFFu]
            ^ g_crc32Table[0][(v >> 24) & 0xFFu];
        bytes += 4;
        length -= 4;
    }

    while (length > 0) {
        crc = g_crc32Table[0][(crc ^ *bytes++) & 0xFFu] ^ (crc >> 8);
        --length;
    }

    return ~crc;
}

uint32_t Crc32Str(const char* str) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str) {
        const uint8_t b = static_cast<uint8_t>(*str++);
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32Str(const char* str, unsigned int maxLen) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str && maxLen-- > 0) {
        const uint8_t b = static_cast<uint8_t>(*str++);
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32StrWide(const wchar_t* str) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str) {
        const uint8_t b = static_cast<uint8_t>(*str++);
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32StrWide(const wchar_t* str, unsigned int maxLen) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str && maxLen-- > 0) {
        const uint8_t b = static_cast<uint8_t>(*str++);
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32StrLower(const char* str, unsigned int maxLen) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str && maxLen-- > 0) {
        const uint8_t b = static_cast<uint8_t>(AnsiToLower(static_cast<unsigned char>(*str++)));
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32StrWideLower(const wchar_t* str, unsigned int maxLen) {
    uint32_t crc = 0xFFFFFFFFu;
    while (*str && maxLen-- > 0) {
        const uint8_t b = static_cast<uint8_t>(AnsiToLower(*str++));
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

uint32_t Crc32StrLower(const _UNICODE_STRING* unicodeStr) {
    uint32_t crc = 0xFFFFFFFFu;
    if (!unicodeStr || !unicodeStr->Buffer) {
        return ~crc;
    }
    const unsigned int count = unicodeStr->Length / sizeof(wchar_t);
    for (unsigned int i = 0; i < count; ++i) {
        const uint8_t b = static_cast<uint8_t>(AnsiToLower(unicodeStr->Buffer[i]));
        crc = g_crc32Table[0][(crc ^ b) & 0xFFu] ^ (crc >> 8);
    }
    return ~crc;
}

} // namespace aw
