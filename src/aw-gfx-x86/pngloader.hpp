#pragma once

#include <vector>

namespace aw::gfx {

class PNGLoader {
public:
    bool LoadFromBuffer(const unsigned char* buffer, unsigned int size);

    std::vector<unsigned char> pixels;
    unsigned long width = 0;
    unsigned long height = 0;
};

} // namespace aw::gfx
