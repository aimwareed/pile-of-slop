#pragma once

#include <cstdint>

namespace aw::gfx {

struct ColorF;

struct Color {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    uint8_t a = 255;

    bool operator!=(const Color& other) const;
    void FromHSV(unsigned char h, unsigned char s, unsigned char v);
    ColorF ToColorF() const;
    void ToHSV(unsigned char& h, unsigned char& s, unsigned char& v);
};

struct ColorF {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 255.0f;

    ColorF() = default;
    ColorF(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}

    bool operator!=(const ColorF& other) const;
    ColorF operator*(const ColorF& other);
    ColorF operator*(float scalar);
    ColorF operator-(const ColorF& other);
    ColorF operator+(const ColorF& other);
    void operator*=(const ColorF& other);
    void operator*=(float scalar);
    void operator+=(const ColorF& other);

    void Clamp();
    Color ToColor() const;
};

ColorF InterpolateColor(ColorF a, ColorF b, float t);

} // namespace aw::gfx
