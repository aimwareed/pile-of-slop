#pragma once

#include <cstdint>

struct _UNICODE_STRING;

namespace aw {

extern uint32_t g_crc32Table[8][256];
inline auto& g_crc32Tables = g_crc32Table;

uint32_t Crc32(const void* data, unsigned int length);
uint32_t Crc32Str(const char* str);
uint32_t Crc32Str(const char* str, unsigned int maxLen);
uint32_t Crc32StrWide(const wchar_t* str);
uint32_t Crc32StrWide(const wchar_t* str, unsigned int maxLen);
uint32_t Crc32StrLower(const char* str, unsigned int maxLen);
uint32_t Crc32StrWideLower(const wchar_t* str, unsigned int maxLen);
uint32_t Crc32StrLower(const _UNICODE_STRING* unicodeStr);

} // namespace aw
