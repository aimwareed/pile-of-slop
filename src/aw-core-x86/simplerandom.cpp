#include "simplerandom.hpp"

#include <bit>
#include <intrin.h>

namespace aw {

template SimpleRandomBase<SimpleRandomBase32>::SimpleRandomBase(int);

SimpleRandomBase32::SimpleRandomBase32() {
    m_state = static_cast<uint32_t>(__rdtsc());
}

int SimpleRandomBase32::Rand15() {
    m_state = 1103515245u * m_state + 12345u;
    return (static_cast<int32_t>(m_state) / 65536) & 0x7fff;
}

int SimpleRandomBase32::Rand32() {
    const uint32_t lo = Rand15() + Rand15();
    const uint32_t hi = Rand15() + Rand15();
    return static_cast<int>((hi << 16) | lo);
}

int SimpleRandomBase32::Rand15Raw() {
    m_state = 1103515245u * m_state + 12345u;
    return static_cast<std::int32_t>(m_state) / 65536;
}

unsigned char SimpleRandomBase32::RandLetter() {
    const int selector = Rand15Raw();
    const int value = Rand15Raw();
    const int letter = ((value >> 16) & 0x7fff) % 25;
    return static_cast<unsigned char>((selector & 1) ? 'a' + letter : 'A' + letter);
}

void SimpleRandomBase32::FillBytes(unsigned char* first, unsigned char* last) {
    while (first != last) {
        *first++ = static_cast<unsigned char>(Rand15Raw());
    }
}

int SimpleRandomBase32::Int32(int minVal, int maxVal) {
    const std::int32_t first = Rand15Raw();
    const std::uint32_t low = static_cast<std::uint32_t>(first) & 0x7fffu;
    const std::uint32_t next = static_cast<std::uint32_t>(Rand15Raw()) & 0x7fffu;
    const std::uint32_t upperA =
        static_cast<std::uint32_t>(Rand15Raw()) & 0x7fffu;
    const std::uint32_t upperB =
        static_cast<std::uint32_t>(Rand15Raw()) & 0x7fffu;
    const std::uint32_t combined =
        (low + next) | ((upperA + upperB) << 16);
    const std::int32_t signedCombined = static_cast<std::int32_t>(combined);
    const std::uint32_t magnitude = signedCombined < 0
                                        ? 0u - combined
                                        : combined;
    const std::uint32_t span =
        static_cast<std::uint32_t>(maxVal) -
        static_cast<std::uint32_t>(minVal) + 1u;
    return static_cast<int>(static_cast<std::uint32_t>(minVal) +
                            magnitude % span);
}

SimpleRandomBase64::SimpleRandomBase64() {
    SetSeed(__rdtsc());
}

SimpleRandomBase64::SimpleRandomBase64(uint64_t seed) {
    SetSeed(seed);
}

void SimpleRandomBase64::SetSeed(uint64_t seed) {
    m_a = seed;
    m_b = 0;
    m_counter = 0;
    for (int i = 0; i < 7; ++i) {
        Rand64();
    }
}

uint64_t SimpleRandomBase64::Rand64() {
    const uint64_t tmp = m_a ^ ++m_counter;
    const uint64_t oldB = m_b;
    m_a = (9ULL * oldB) ^ (oldB >> 11);
    m_b = tmp + std::rotl(oldB, 24);
    return tmp;
}

template <>
float SimpleRandomBase<SimpleRandomBase32>::Float(float minVal, float maxVal) {
    return static_cast<float>(Rand15()) * (1.0f / 32767.0f) * (maxVal - minVal) + minVal;
}

template <>
float SimpleRandomBase<SimpleRandomBase64>::Float(float minVal, float maxVal) {
    const uint64_t r = Rand64() & 0xFFFFFFULL;
    return static_cast<float>(r) * (1.0f / 16777215.0f) * (maxVal - minVal) + minVal;
}

template <>
int SimpleRandomBase<SimpleRandomBase64>::Int(int minVal, int maxVal) {
    const uint32_t low = static_cast<uint32_t>(Rand64());
    // The x86 absolute value and signed remainder operate on the low dword.
    const uint32_t absoluteBits = (low & 0x80000000u) ? 0u - low : low;
    const int32_t magnitude = static_cast<int32_t>(absoluteBits);
    const int32_t span = static_cast<int32_t>(uint32_t(maxVal) - uint32_t(minVal) + 1u);
    return static_cast<int32_t>(uint32_t(minVal) + uint32_t(magnitude % span));
}

unsigned char SimpleRandomByte(int seed) {
    return static_cast<unsigned char>(109u * static_cast<uint32_t>(seed) + 57u);
}

int SimpleRandomInt(int seed) {
    return static_cast<int32_t>(1103515245u * static_cast<uint32_t>(seed) + 12345u);
}

std::wstring SimpleRandomWideString(int length) {
    SimpleRandomBase32 random;
    std::wstring result;
    if (length > 0) {
        result.reserve(static_cast<std::size_t>(length));
    }
    for (int index = 0; index < length; ++index) {
        result.push_back(static_cast<wchar_t>(random.RandLetter()));
    }
    return result;
}

SimpleRandomBase64& SharedSimpleRandom() {
    static SimpleRandomBase64 random;
    return random;
}

} // namespace aw
