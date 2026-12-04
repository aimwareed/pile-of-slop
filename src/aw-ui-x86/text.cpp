#include "text.hpp"
#include "objectupdate.hpp"

namespace aw::ui {
Text::Text(ObjectBase* parent) : Object(parent) {
    editor.textColor = {255, 255, 255, 255};
    editor.flags = 19;
    editor.padding = 0;
}

bool Text::AllowVarHelper() { return false; }

void Text::Update(ObjectUpdate& update) {
    const Rect box = CalcRect(update);
    editor.bounds = box;
    editor.Update(update);
    update.origin = {box.x, box.y + editor.extent.y};
}
} // namespace aw::ui
