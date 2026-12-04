#pragma once

#include <cstdint>

namespace aw {

class SimpleRandomBase32 {
public:
    SimpleRandomBase32();
    explicit SimpleRandomBase32(int seed) : m_state(static_cast<uint32_t>(seed)) {}

    int Rand15();
    int Rand32();

protected:
    // Field names are inferred from the x86 state transitions.
    uint32_t m_state;
};

class SimpleRandomBase64 {
public:
    SimpleRandomBase64();
    explicit SimpleRandomBase64(uint64_t seed);

    void SetSeed(uint64_t seed);
    uint64_t Rand64();

protected:
    // Field names are inferred. The x86 routines read these qwords at 0, 8 and 16.
    uint64_t m_a;
    uint64_t m_b;
    uint64_t m_counter;
};

static_assert(sizeof(SimpleRandomBase32) == 4);
static_assert(sizeof(SimpleRandomBase64) == 24);

template <typename TBase>
class SimpleRandomBase : public TBase {
public:
    using TBase::TBase;
    SimpleRandomBase() = default;
    explicit SimpleRandomBase(int seed) : TBase(seed) {}

    float Float(float minVal, float maxVal);
    int Int(int minVal, int maxVal);
};

unsigned char SimpleRandomByte(int seed);
int SimpleRandomInt(int seed);

} // namespace aw
