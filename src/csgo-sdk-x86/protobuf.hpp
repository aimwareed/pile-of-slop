#pragma once
#include <cstdint>

namespace aw::csgo::sdk {

class ProtobufReader {
public:
    ProtobufReader(const void* data, unsigned int size)
        : data_(static_cast<const std::uint8_t*>(data)), size_(size) {}

    bool Read(int field, int occurrence, void* output, unsigned int capacity);

private:
    const std::uint8_t* data_;
    unsigned int size_;
};

}
