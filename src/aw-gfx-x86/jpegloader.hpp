#pragma once

#include <vector>

namespace aw::gfx {

class JPEGLoader {
public:
    bool LoadFromBuffer(const unsigned char* buffer, unsigned int size);

    std::vector<unsigned char> pixels;
    unsigned int width = 0;
    unsigned int height = 0;
};

} // namespace aw::gfx
