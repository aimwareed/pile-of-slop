#include "hsv.hpp"

unsigned int hsv2rgb(unsigned char h, unsigned char s, unsigned char v) {
    if (s == 0) {
        return static_cast<unsigned int>(v)
             | (static_cast<unsigned int>(v) << 8)
             | (static_cast<unsigned int>(v) << 16);
    }

    const unsigned char region = h / 43;
    const unsigned char remainder = (h - region * 43) * 6;

    const unsigned int p = (v * (255 - s)) >> 8;
    const unsigned int q = (v * (255 - ((s * remainder) >> 8))) >> 8;
    const unsigned int t = (v * (255 - ((s * (255 - remainder)) >> 8))) >> 8;

    unsigned char r = 0, g = 0, b = 0;
    switch (region) {
        case 0: r = v; g = static_cast<unsigned char>(t); b = static_cast<unsigned char>(p); break;
        case 1: r = static_cast<unsigned char>(q); g = v; b = static_cast<unsigned char>(p); break;
        case 2: r = static_cast<unsigned char>(p); g = v; b = static_cast<unsigned char>(t); break;
        case 3: r = static_cast<unsigned char>(p); g = static_cast<unsigned char>(q); b = v; break;
        case 4: r = static_cast<unsigned char>(t); g = static_cast<unsigned char>(p); b = v; break;
        default: r = v; g = static_cast<unsigned char>(p); b = static_cast<unsigned char>(q); break;
    }
    return static_cast<unsigned int>(r)
         | (static_cast<unsigned int>(g) << 8)
         | (static_cast<unsigned int>(b) << 16);
}

unsigned int rgb2hsv(unsigned char r, unsigned char g, unsigned char b) {
    const unsigned char rgbMin = r < g ? (r < b ? r : b) : (g < b ? g : b);
    const unsigned char rgbMax = r > g ? (r > b ? r : b) : (g > b ? g : b);

    if (rgbMax == 0) {
        return 0;
    }

    const int delta = rgbMax - rgbMin;
    const unsigned char v = rgbMax;
    const unsigned char s = static_cast<unsigned char>(255 * delta / rgbMax);
    if (s == 0) {
        return static_cast<unsigned int>(v) << 16;
    }

    int h = 0;
    if (rgbMax == r) {
        h = 43 * (g - b) / delta;
    } else if (rgbMax == g) {
        h = 85 + 43 * (b - r) / delta;
    } else {
        h = 171 + 43 * (r - g) / delta; // signed byte wrapping -85 == 171
    }

    return static_cast<unsigned int>(static_cast<unsigned char>(h))
         | (static_cast<unsigned int>(s) << 8)
         | (static_cast<unsigned int>(v) << 16);
}
