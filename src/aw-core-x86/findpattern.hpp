#pragma once

#include <initializer_list>

namespace aw {

unsigned int FindPattern(unsigned int start, unsigned int size, unsigned int targetCrc32, unsigned int bitmask, bool required);
unsigned int FindPattern(unsigned int start, unsigned int size, const unsigned char* pattern, const unsigned char* mask, unsigned int length, bool required);
unsigned int FindPattern(unsigned int start, unsigned int size, std::initializer_list<unsigned char> pattern, std::initializer_list<unsigned char> mask, bool required);

} // namespace aw
