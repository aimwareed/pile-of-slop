#include "objectupdate.hpp"
#include "dpi.hpp"
#include "objectmgr.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

namespace aw::ui {

Coord ObjectUpdate::CalcDpi(Coord coord) {
    return {dpi->VirtualToPhysical(coord.x), dpi->VirtualToPhysical(coord.y)};
}

int ObjectUpdate::CalcDpi(int value) {
    return dpi->VirtualToPhysical(value);
}

float ObjectUpdate::CalcDpi(float value) {
    return (static_cast<float>(dpi->Get()) * value) * (1.0f / 96.0f);
}

ObjectChildUpdate::ObjectChildUpdate(ObjectBase* child, ObjectUpdate& update, bool clip, bool checkLock)
    : update(update), savedColor(update.render->GetRenderList().ColorModulation()),
      savedCursor(update.cursor), savedDisabled(update.disabled) {
    if (child->GetFlag(ObjectFlag::Disabled)) {
        update.render->GetRenderList().ColorModulation() = savedColor * gfx::ColorF{0.25f, 0.25f, 0.25f, 0.75f};
        update.cursor.MakeInvalid();
        update.disabled = true;
    }
    if (clip) {
        const auto& box = update.render->GetRenderList().GetScissor();
        const int right = detail::addPixels(box.x, box.w);
        const int bottom = detail::addPixels(box.y, box.h);
        if (update.cursor.x < box.x || update.cursor.y < box.y ||
            update.cursor.x > right || update.cursor.y > bottom) {
            update.cursor.MakeInvalid();
        }
    }
    if (checkLock) {
        auto* locked = update.objectMgr->locked;
        if (locked) {
            if (locked == child || locked == child->parent) update.cursor = update.originalCursor;
            else update.cursor.MakeInvalid();
        }
    }
}

ObjectChildUpdate::~ObjectChildUpdate() {
    update.render->GetRenderList().ColorModulation() = savedColor;
    update.cursor = savedCursor;
    update.disabled = savedDisabled;
}

} // namespace aw::ui
