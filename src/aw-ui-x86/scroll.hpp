#pragma once

#include "coord.hpp"

namespace aw::ui {
class ObjectUpdate;
namespace component {
class Scroll {
public:
    bool IsScrollShown();
    void ScrollToBottom();
    void ScrollToPos(int position);
    void SetRect(const Rect& viewport, const Rect& content);
    void Update(ObjectUpdate& update);

    // Inferred from hit testing, wheel movement and the thumb draw.
    Rect viewport{Rect::Uninitialized{}}, content{Rect::Uninitialized{}};
    Coord offset;
    bool dragging = false;
    float hover = 0;
    int bottomFrames = 0, minimumOverflow = 0;
};
static_assert(sizeof(Scroll) == 56);
} // namespace component
} // namespace aw::ui
