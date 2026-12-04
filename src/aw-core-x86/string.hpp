#pragma once

#include <cstdint>
#include <string>
#include <string_view>

struct _UNICODE_STRING;

namespace aw {

void AnsiLower(std::string& str);
bool AnsiLowerAnsi(std::string_view haystack, std::string_view needle);
bool AnsiLowerCompare(std::string_view a, std::string_view b);
int AnsiToLower(int ch);
unsigned char HexToNibble(char ch);

unsigned int UTF8ToUTF32(const char* src, char32_t* outCodepoint);
unsigned int UTF32ToUTF8(char32_t codepoint, char* outUtf8);
unsigned int UTF32ToUTF16(char32_t codepoint, wchar_t* outUtf16);
std::wstring UTF8ToUTF16(std::string_view utf8);
std::string UTF16ToUTF8(std::wstring_view utf16);
std::string UTF16ToUTF8(const _UNICODE_STRING* unicodeStr);
unsigned int UTF8CharCount(const char* str, unsigned int byteLength);

} // namespace aw
