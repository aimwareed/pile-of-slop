#include "window.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui {

void Window::Update(ObjectUpdate& update) {
    auto* manager = update.context->objectMgr;
    if (update.input->IsButtonPressed(toggleButton)) {
        open = !open;
        if (open) manager->topMost = this;
    }
    fade = open ? std::min(1.0f, fade + update.deltaSeconds * 15.0f)
                : std::max(0.0f, fade - update.deltaSeconds * 7.5f);
    if (movementDisabled) {
        open = true;
        fade = 1.0f;
    } else if (fade <= 0.0f) {
        helperOpen = false;
        if (update.objectMgr->locked == helperObject) update.objectMgr->SetObjectLock(nullptr);
        return;
    }
    auto& list = update.render->GetRenderList();
    if (fade < 1.0f) {
        list.ColorModulation() = {1, 1, 1, fade};
        Matrix2x3 transform;
        transform.m[0][0] = transform.m[1][1] = fade;
        transform.m[0][2] = (rect.x + update.CalcDpi(rect.w) / 2) * (1.0f - fade);
        transform.m[1][2] = (rect.y + update.CalcDpi(rect.h) / 2) * (1.0f - fade);
        list.SetTransform2D(transform, false);
        update.state74 = false;
    }
    if (manager->hoveredWindow && manager->hoveredWindow != this) update.cursor.MakeInvalid();
    HandleMovement(update);
    auto resizeGrip = [&] {
        const int side = update.CalcDpi(16);
        const Rect box = CalcRect(update);
        return Rect{box.x + box.w - side, box.y + box.h - side, side, side};
    };
    if (resizable) {
        const Rect grip = resizeGrip();
        if (update.input->IsButtonDown(hk::Button::Mouse1)) {
            if (update.input->IsButtonPressed(hk::Button::Mouse1) && grip.IsOver(update.cursor)) resizing = true;
            if (resizing) {
                auto size = [&](int cursor, int origin, int screen, int minimum) {
                    return std::max(minimum, std::min(update.dpi->PhysicalToVirtual(cursor - origin),
                                                      update.dpi->PhysicalToVirtual(screen)));
                };
                rect.w = size(update.originalCursor.x, rect.x, update.render->GetScreenWidth(), minimumSize.x);
                rect.h = size(update.originalCursor.y, rect.y, update.render->GetScreenHeight(), minimumSize.y);
                OnResize();
            }
        } else {
            resizing = false;
        }
    }

    WindowUpdate frame(this, update);
    if (showShadow && !movementDisabled) {
        gfx::CanvasBoxShadow shadow(&list);
        shadow.SetColor({0, 0, 0, 127});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(32)));
        shadow.DrawOutline(frame.bounds);
    }
    DrawHeader(frame);
    if (showBackground) {
        const auto modulation = list.ColorModulation();
        auto& theme = *update.theme;
        if (modulation.a >= 1.0f) {
            background.Update(update, frame.body, theme.lowPolyBackground1->value, theme.lowPolyBackground2->value);
        } else {
            gfx::CanvasRect fill(&list, nullptr);
            fill.SetColor(theme.lowPolyBackground2->value);
            fill.DrawFilled(frame.body);
        }
        list.ColorModulation() = modulation;
    }
    DrawFooter(frame);
    if (showOutline) {
        auto border = update.theme->border->value;
        if (roundedCorners) {
            gfx::CanvasRoundRect outline(&list);
            outline.SetColor(border);
            outline.SetRoundFactor(frame.radius);
            outline.Draw(frame.bounds, false);
        } else {
            gfx::CanvasRect outline(&list, nullptr);
            outline.SetColor(border);
            outline.DrawOutline(frame.bounds, 1.0f);
        }
    }
    if (resizable) {
        const Rect grip = resizeGrip();
        if (resizing || grip.IsOver(update.cursor)) {
            gfx::CanvasRect icon(&list, update.resources->resizeIcon.Get());
            icon.DrawFilled(grip);
        }
    }
    UpdateHeaderButtons(frame);
    UpdateWindow(frame);
    update.origin.y += frame.header.h;
    update.window = this;
    ObjectBase::Update(update);
    update.window = nullptr;
    update.cursor = update.originalCursor;
    update.object68 = this;
    while (!topmostObjects.empty()) {
        const auto entry = topmostObjects.front();
        gfx::AutoScissorScope clip(update.render, entry.scissor);
        update.origin = entry.origin;
        entry.object->Update(update);
        topmostObjects.pop_front();
    }
    update.object68 = nullptr;
    DrawVarHelper(update);
    if (search) search->PostUpdate(update);
    if (fade < 1.0f) {
        list.ColorModulation() = {1, 1, 1, 1};
        list.SetTransform2D(Matrix2x3::Identity, true);
    }
}

} // namespace aw::ui
