#include "xmlobject.hpp"

namespace aw::ui {

XMLObject::XMLObject(ObjectBase* parent) : Object(parent) {
    SetRect(Rect{});
}

XMLObject::~XMLObject() {
    DeleteAllChildren();
}

} // namespace aw::ui
