#include "scroll.hpp"
#include "objectupdate.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <limits>
#include <xmmintrin.h>

namespace aw::ui::component {
using detail::addPixels;
using detail::subtractPixels;

bool Scroll::IsScrollShown() {
    return subtractPixels(content.h, viewport.h) > minimumOverflow;
}

void Scroll::ScrollToBottom() {
    offset.y = std::numeric_limits<int>::min();
    bottomFrames = 3;
}

void Scroll::ScrollToPos(int position) { offset.y = position; }

void Scroll::SetRect(const Rect& view, const Rect& full) {
    viewport = view;
    content = full;
}

void Scroll::Update(ObjectUpdate& update) {
    const int overflow = subtractPixels(content.h, viewport.h);
    if (overflow <= minimumOverflow) {
        offset.y = 0;
        return;
    }
    if (bottomFrames > 0) offset.y = std::numeric_limits<int>::min();
    bottomFrames = subtractPixels(bottomFrames, 1);
    const int width = update.CalcDpi(16);
    // CVTTSS2SI also defines the result when a thumb fills its entire track.
    auto truncate = [](float f) { return _mm_cvttss_si32(_mm_set_ss(f)); };
    const int height = std::max(truncate((static_cast<float>(viewport.h) / content.h) * viewport.h), width);
    Rect thumb{addPixels(viewport.x, subtractPixels(viewport.w, width)), viewport.y, width, viewport.h};
    if (thumb.IsOver(update.cursor)) {
        hover = std::min(update.deltaSeconds * 15.0f + hover, 1.0f);
        if (update.input->IsButtonPressed(hk::Button::Mouse1)) dragging = true;
    } else {
        hover = std::max(hover - update.deltaSeconds * 7.5f, 0.0f);
    }
    if (!update.input->IsButtonDown(hk::Button::Mouse1)) dragging = false;
    const float travel = static_cast<float>(subtractPixels(viewport.h, height));
    if (viewport.IsOver(update.cursor))
        offset.y = addPixels(offset.y, truncate(update.CalcDpi(24) * update.input->GetScrollDelta()));
    if (dragging) {
        hover = 1.0f;
        const int y = subtractPixels(subtractPixels(update.originalCursor.y, height / 2), viewport.y);
        offset.y = subtractPixels(0, truncate((static_cast<float>(y) / travel) * overflow));
    }
    offset.y = std::min(std::max(offset.y, subtractPixels(0, overflow)), 0);
    thumb.y = subtractPixels(thumb.y, truncate((static_cast<float>(offset.y) / overflow) * travel));
    thumb.h = height;
    thumb.Margin(update.CalcDpi(6));
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    gfx::CanvasRoundRect canvas(list);
    canvas.SetRoundFactor(static_cast<float>(update.CalcDpi(2)));
    const auto shade = static_cast<uint8_t>(100u + static_cast<unsigned>(truncate(hover * 50.0f)));
    canvas.SetColor({shade, shade, shade, 255});
    canvas.Draw(thumb, true);
}
} // namespace aw::ui::component
