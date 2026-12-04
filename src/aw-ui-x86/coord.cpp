#include "coord.hpp"

namespace aw::ui {

bool Coord::IsInvalid() const {
    return x == -10000 && y == -10000;
}

void Coord::MakeInvalid() {
    x = -10000;
    y = -10000;
}

bool Rect::IsOver(const Coord& pos) const {
    return pos.x >= x && pos.x < detail::addPixels(x, w) && pos.y >= y && pos.y < detail::addPixels(y, h);
}

void Rect::Margin(int amount) {
    x = detail::addPixels(x, amount);
    y = detail::addPixels(y, amount);
    w = detail::subtractPixels(w, detail::addPixels(amount, amount));
    h = detail::subtractPixels(h, detail::addPixels(amount, amount));
}

void Rect::Padding(int amount) {
    x = detail::subtractPixels(x, amount);
    y = detail::subtractPixels(y, amount);
    w = detail::addPixels(w, detail::addPixels(amount, amount));
    h = detail::addPixels(h, detail::addPixels(amount, amount));
}

} // namespace aw::ui
