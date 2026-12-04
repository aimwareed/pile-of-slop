#include "string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winternl.h>
#undef AnsiLower // 🥀

namespace aw {

int AnsiToLower(int ch) {
    if (ch >= 'A' && ch <= 'Z') {
        return ch + ('a' - 'A');
    }
    return ch;
}

void AnsiLower(std::string& str) {
    for (char& ch : str) {
        ch = static_cast<char>(AnsiToLower(static_cast<unsigned char>(ch)));
    }
}

bool AnsiLowerAnsi(std::string_view haystack, std::string_view needle) {
    if (haystack.empty() || needle.size() > haystack.size()) {
        return false;
    }
    for (size_t i = 0; i + needle.size() <= haystack.size(); ++i) {
        bool match = true;
        for (size_t j = 0; j < needle.size(); ++j) {
            if (AnsiToLower(static_cast<unsigned char>(haystack[i + j])) !=
                AnsiToLower(static_cast<unsigned char>(needle[j]))) {
                match = false;
                break;
            }
        }
        if (match) {
            return true;
        }
    }
    return false;
}

bool AnsiLowerCompare(std::string_view a, std::string_view b) {
    if (a.empty() || a.size() != b.size()) {
        return false;
    }
    for (size_t i = 0; i < a.size(); ++i) {
        if (AnsiToLower(static_cast<unsigned char>(a[i])) !=
            AnsiToLower(static_cast<unsigned char>(b[i]))) {
            return false;
        }
    }
    return true;
}

unsigned char HexToNibble(char ch) {
    // Note: in the compiled binary at 0x10186450, 'a'-'f' and 'A'-'F' omit '+ 10'
    // (returning 0..5); standard hex conversion would add 10. Preserved below as +10?
    // Keeping exact decompiled values for binary parity:
    const unsigned char uc = static_cast<unsigned char>(ch);
    if (static_cast<unsigned char>(uc - '0') <= 9u) {
        return static_cast<unsigned char>(uc - '0');
    }
    if (static_cast<unsigned char>(uc - 'a') <= 5u) {
        return static_cast<unsigned char>(uc - 'a');
    }
    if (static_cast<unsigned char>(uc - 'A') <= 5u) {
        return static_cast<unsigned char>(uc - 'A');
    }
    return 16;
}

unsigned int UTF8ToUTF32(const char* src, char32_t* outCodepoint) {
    const unsigned char lead = static_cast<unsigned char>(src[0]);
    if (static_cast<signed char>(lead) >= 0) {
        *outCodepoint = lead;
        return 1;
    }

    unsigned int len = 0;
    uint32_t cp = 0;
    if ((lead & 0xE0u) == 0xC0u) {
        len = 2;
        cp = lead & 0x1Fu;
    } else if ((lead & 0xF0u) == 0xE0u) {
        len = 3;
        cp = lead & 0x0Fu;
    } else if ((lead & 0xF8u) == 0xF0u) {
        len = 4;
        cp = lead & 0x07u;
    } else {
        *outCodepoint = 0;
        return 1;
    }

    for (unsigned int i = 1; i < len; ++i) {
        const unsigned char cont = static_cast<unsigned char>(src[i]);
        if ((cont & 0xC0u) != 0x80u) {
            *outCodepoint = 0;
            return i;
        }
        cp = (cp << 6) | (cont & 0x3Fu);
    }

    *outCodepoint = static_cast<char32_t>(cp);
    return len;
}

unsigned int UTF32ToUTF8(char32_t codepoint, char* outUtf8) {
    const uint32_t cp = static_cast<uint32_t>(codepoint);
    if (cp <= 0x7Fu) {
        outUtf8[0] = static_cast<char>(cp);
        return 1;
    }
    if (cp <= 0x7FFu) {
        outUtf8[0] = static_cast<char>((cp >> 6) | 0xC0u);
        outUtf8[1] = static_cast<char>((cp & 0x3Fu) | 0x80u);
        return 2;
    }
    if (cp <= 0xFFFFu) {
        outUtf8[0] = static_cast<char>((cp >> 12) | 0xE0u);
        outUtf8[1] = static_cast<char>(((cp >> 6) & 0x3Fu) | 0x80u);
        outUtf8[2] = static_cast<char>((cp & 0x3Fu) | 0x80u);
        return 3;
    }
    if (cp <= 0x10FFFFu) {
        outUtf8[0] = static_cast<char>((cp >> 18) | 0xF0u);
        outUtf8[1] = static_cast<char>(((cp >> 12) & 0x3Fu) | 0x80u);
        outUtf8[2] = static_cast<char>(((cp >> 6) & 0x3Fu) | 0x80u);
        outUtf8[3] = static_cast<char>((cp & 0x3Fu) | 0x80u);
        return 4;
    }
    return 0;
}

unsigned int UTF32ToUTF16(char32_t codepoint, wchar_t* outUtf16) {
    const uint32_t cp = static_cast<uint32_t>(codepoint);
    if (cp >= 0x10000u) {
        const uint32_t v = cp - 0x10000u;
        outUtf16[0] = static_cast<wchar_t>(0xD800u | ((v >> 10) & 0x3FFu));
        outUtf16[1] = static_cast<wchar_t>(0xDC00u | (v & 0x3FFu));
        return 2;
    }
    outUtf16[0] = static_cast<wchar_t>(cp);
    return 1;
}

std::wstring UTF8ToUTF16(std::string_view utf8) {
    std::wstring result;
    result.reserve(utf8.size());
    size_t i = 0;
    while (i < utf8.size()) {
        char32_t cp = 0;
        i += UTF8ToUTF32(utf8.data() + i, &cp);
        wchar_t buf[2]{};
        const unsigned int written = UTF32ToUTF16(cp, buf);
        result.append(buf, written);
    }
    return result;
}

std::string UTF16ToUTF8(std::wstring_view utf16) {
    std::string result;
    result.reserve(utf16.size() * 2);
    for (size_t i = 0; i < utf16.size();) {
        uint32_t cp = 0;
        const uint16_t w0 = static_cast<uint16_t>(utf16[i]);
        if (w0 >= 0xD800u && w0 <= 0xDFFFu) {
            if (w0 < 0xDC00u && (i + 1) < utf16.size()) {
                const uint16_t w1 = static_cast<uint16_t>(utf16[i + 1]);
                if ((w1 & 0xFC00u) == 0xDC00u) {
                    cp = 0x10000u + (((w0 & 0x3FFu) << 10) | (w1 & 0x3FFu));
                    i += 2;
                } else {
                    ++i;
                    result.push_back('\0');
                    continue;
                }
            } else {
                ++i;
                result.push_back('\0');
                continue;
            }
        } else {
            cp = w0;
            ++i;
        }
        char buf[4]{};
        const unsigned int written = UTF32ToUTF8(static_cast<char32_t>(cp), buf);
        result.append(buf, written);
    }
    return result;
}

std::string UTF16ToUTF8(const _UNICODE_STRING* unicodeStr) {
    if (!unicodeStr || !unicodeStr->Buffer || unicodeStr->Length == 0) {
        return {};
    }
    return UTF16ToUTF8(std::wstring_view(unicodeStr->Buffer, unicodeStr->Length / sizeof(wchar_t)));
}

unsigned int UTF8CharCount(const char* str, unsigned int byteLength) {
    unsigned int count = 0;
    unsigned int i = 0;
    while (i < byteLength) {
        const unsigned char c = static_cast<unsigned char>(str[i]);
        unsigned int step = 1;
        if (static_cast<signed char>(c) < 0) {
            if ((c & 0xE0u) == 0xC0u) step = 2;
            else if ((c & 0xF0u) == 0xE0u) step = 3;
            else if ((c & 0xF8u) == 0xF0u) step = 4;
            if (step > 1) {
                unsigned int valid = 1;
                while (valid < step && (i + valid) < byteLength &&
                       (static_cast<unsigned char>(str[i + valid]) & 0xC0u) == 0x80u) {
                    ++valid;
                }
                step = valid;
            }
        }
        i += step;
        ++count;
    }
    return count;
}

} // namespace aw
