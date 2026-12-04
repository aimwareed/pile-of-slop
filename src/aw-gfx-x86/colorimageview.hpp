#pragma once

#include "color.hpp"

namespace aw::gfx {

class ColorImageView {
public:
    ColorImageView(unsigned char* data, int width, int height);

    static void Downscale2x(ColorImageView* src, ColorImageView* dst);
    Color* GetPixel(int x, int y, bool boundsCheck);

private:
    unsigned char* m_data = nullptr;
    int m_width = 0;
    int m_height = 0;
};

} // namespace aw::gfx
