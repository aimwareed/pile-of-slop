#include "rsrc.hpp"

#include <cstring>

namespace aw::rsrc {

std::vector<unsigned char> Resource::Decrypt() const {
    std::vector<unsigned char> out;
    if (!data || size == 0) {
        return out;
    }

    out.reserve(size);
    uint8_t keyBytes[4]{};
    std::memcpy(keyBytes, &key, sizeof(keyBytes));

    for (unsigned int i = 0; i < size; ++i) {
        out.push_back(static_cast<uint8_t>(data[i] ^ (i + keyBytes[i & 3])));
    }
    return out;
}

} // namespace aw::rsrc
