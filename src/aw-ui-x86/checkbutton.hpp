#pragma once
#include "coord.hpp"

namespace aw::ui {
class ObjectUpdate;
namespace component {
class CheckButton {
public:
    void Draw(ObjectUpdate& update);
    void Update(ObjectUpdate& update);
    Rect bounds{0, 0, 24, 24};
    bool checked = false;
    float hover = 0, checkAmount = 0;
    int style = 0;
};
} // namespace component
} // namespace aw::ui
