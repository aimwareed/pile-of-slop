#pragma once

namespace aw::ui {

namespace detail {
// Layout arithmetic in the x86 routines wraps before the signed comparisons.
constexpr int addPixels(int a, int b) {
    return static_cast<int>(static_cast<unsigned int>(a) + static_cast<unsigned int>(b));
}
constexpr int subtractPixels(int a, int b) {
    return static_cast<int>(static_cast<unsigned int>(a) - static_cast<unsigned int>(b));
}
}

class Coord {
public:
    int x = 0;
    int y = 0;

    Coord() = default;
    Coord(int x_, int y_) : x(x_), y(y_) {}

    bool IsInvalid() const;
    void MakeInvalid();
};

class Rect {
public:
    int x, y, w, h;

    Rect() : Rect(0, 0, 0, 0) {}
    // These embedded rectangles are first written by the parent's layout pass.
    struct Uninitialized {};
    explicit Rect(Uninitialized) {}
    Rect(int x_, int y_, int w_, int h_) : x(x_), y(y_), w(w_), h(h_) {}

    bool IsOver(const Coord& pos) const;
    void Margin(int amount);
    void Padding(int amount);
};

} // namespace aw::ui
