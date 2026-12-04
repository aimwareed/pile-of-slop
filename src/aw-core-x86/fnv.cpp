#include "fnv.hpp"

namespace aw {

unsigned int FnvHash(const char* data, int length) {
    unsigned int hash = 0x811C9DC5u; // -2128831035
    for (int i = 0; i < length; ++i) {
        hash = 0x01000193u * (hash ^ static_cast<unsigned int>(data[i]));
    }
    return hash;
}

} // namespace aw
