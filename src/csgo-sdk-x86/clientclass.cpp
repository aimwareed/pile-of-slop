#include "clientclass.hpp"
#include <bit>
#include <cstring>

namespace aw::csgo::sdk {
Variant::Variant() {}

Variant::Variant(SendPropType type, void* data) : type(type) {
    words[0] = words[1] = words[2] = 0;
    std::size_t bytes = 4;
    if (type == SendPropType::Vector) bytes = 12;
    else if (type == SendPropType::VectorXY || type == SendPropType::Int64) bytes = 8;
    std::memcpy(words, data, bytes);
}

bool Variant::operator!=(const Variant& other) {
    if (type != other.type) return true;
    switch (type) {
    case SendPropType::Vector:
    case SendPropType::VectorXY:
    case SendPropType::Float: {
        const int count = type == SendPropType::Vector ? 3 : type == SendPropType::VectorXY ? 2 : 1;
        for (int i = 0; i < count; ++i) {
            if (std::bit_cast<float>(words[i]) != std::bit_cast<float>(other.words[i])) return true;
        }
        return false;
    }
    case SendPropType::Int64:
        return words[0] != other.words[0] || words[1] != other.words[1];
    default:
        return words[0] != other.words[0];
    }
}

SendPropType RecvProp::GetType() {
    if (type == SendPropType::Int && std::strncmp(name, "m_fl", 4) == 0) return SendPropType::Float;
    return type;
}
} // namespace aw::csgo::sdk
