#include "color.hpp"
#include "hsv.hpp"

#include <algorithm>

namespace aw::gfx {

bool Color::operator!=(const Color& other) const {
    return r != other.r || g != other.g || b != other.b || a != other.a;
}

void Color::FromHSV(unsigned char h, unsigned char s, unsigned char v) {
    const unsigned int packed = hsv2rgb(h, s, v);
    r = static_cast<uint8_t>(packed & 0xFF);
    g = static_cast<uint8_t>((packed >> 8) & 0xFF);
    b = static_cast<uint8_t>((packed >> 16) & 0xFF);
    a = 255;
}

ColorF Color::ToColorF() const {
    return {
        static_cast<float>(r),
        static_cast<float>(g),
        static_cast<float>(b),
        static_cast<float>(a)
    };
}

void Color::ToHSV(unsigned char& h, unsigned char& s, unsigned char& v) {
    const unsigned int packed = rgb2hsv(r, g, b);
    h = static_cast<unsigned char>(packed & 0xFF);
    s = static_cast<unsigned char>((packed >> 8) & 0xFF);
    v = static_cast<unsigned char>((packed >> 16) & 0xFF);
}

bool ColorF::operator!=(const ColorF& other) const {
    return r != other.r || g != other.g || b != other.b || a != other.a;
}

ColorF ColorF::operator*(const ColorF& other) {
    return {r * other.r, g * other.g, b * other.b, a * other.a};
}

ColorF ColorF::operator*(float scalar) {
    return {r * scalar, g * scalar, b * scalar, a * scalar};
}

ColorF ColorF::operator-(const ColorF& other) {
    return {r - other.r, g - other.g, b - other.b, a - other.a};
}

ColorF ColorF::operator+(const ColorF& other) {
    return {r + other.r, g + other.g, b + other.b, a + other.a};
}

void ColorF::operator*=(const ColorF& other) {
    r *= other.r;
    g *= other.g;
    b *= other.b;
    a *= other.a;
}

void ColorF::operator*=(float scalar) {
    r *= scalar;
    g *= scalar;
    b *= scalar;
    a *= scalar;
}

void ColorF::operator+=(const ColorF& other) {
    r += other.r;
    g += other.g;
    b += other.b;
    a += other.a;
}

void ColorF::Clamp() {
    r = std::clamp(r, 0.0f, 255.0f);
    g = std::clamp(g, 0.0f, 255.0f);
    b = std::clamp(b, 0.0f, 255.0f);
    a = std::clamp(a, 0.0f, 255.0f);
}

Color ColorF::ToColor() const {
    return {
        static_cast<uint8_t>(static_cast<int>(r)),
        static_cast<uint8_t>(static_cast<int>(g)),
        static_cast<uint8_t>(static_cast<int>(b)),
        static_cast<uint8_t>(static_cast<int>(a))
    };
}

ColorF InterpolateColor(ColorF a, ColorF b, float t) {
    if (t == 0.0f) {
        return a;
    }
    if (t == 1.0f) {
        return b;
    }
    if (a.r == b.r && a.g == b.g && a.b == b.b) {
        b.a = (b.a - a.a) * t + a.a;
        return b;
    }

    const unsigned int hsvA = rgb2hsv(static_cast<unsigned char>(a.r), static_cast<unsigned char>(a.g), static_cast<unsigned char>(a.b));
    const unsigned int hsvB = rgb2hsv(static_cast<unsigned char>(b.r), static_cast<unsigned char>(b.g), static_cast<unsigned char>(b.b));

    const float hA = static_cast<float>(hsvA & 0xFF);
    const float sA = static_cast<float>((hsvA >> 8) & 0xFF);
    const float vA = static_cast<float>((hsvA >> 16) & 0xFF);

    const float hB = static_cast<float>(hsvB & 0xFF);
    const float sB = static_cast<float>((hsvB >> 8) & 0xFF);
    const float vB = static_cast<float>((hsvB >> 16) & 0xFF);

    const unsigned int rgb = hsv2rgb(
        static_cast<unsigned char>((hB - hA) * t + hA),
        static_cast<unsigned char>((sB - sA) * t + sA),
        static_cast<unsigned char>((vB - vA) * t + vA)
    );

    return {
        static_cast<float>(rgb & 0xFF),
        static_cast<float>((rgb >> 8) & 0xFF),
        static_cast<float>((rgb >> 16) & 0xFF),
        (b.a - a.a) * t + a.a
    };
}

} // namespace aw::gfx
