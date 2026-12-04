#include "round.hpp"

#include <cmath>

namespace aw {

float RoundFloat(float value, float step) {
    const float quotient = (step * 0.5f + value) / step;
    // Adding 2^23 rounds the magnitude to an integer at binary32 precision.
    constexpr float integerThreshold = 8388608.0f;
    const float bias = std::copysign(std::fabs(quotient) < integerThreshold ? integerThreshold : 0.0f,
                                     quotient);
    const float nearest = (quotient + bias) - bias;
    const float correction = nearest - quotient <= 0.0f ? 0.0f : 1.0f;
    return (nearest - correction) * step;
}

} // namespace aw
