#pragma once

#include <cstdint>
#include <vector>

namespace aw::rsrc {

struct Resource {
    const unsigned char* data = nullptr;
    unsigned int size = 0;
    const char* ext = nullptr;
    unsigned int key = 0;

    Resource() = default;
    constexpr Resource(const unsigned char* data_, unsigned int size_, const char* ext_, unsigned int key_)
        : data(data_), size(size_), ext(ext_), key(key_) {}

    std::vector<unsigned char> Decrypt() const;
};

} // namespace aw::rsrc
