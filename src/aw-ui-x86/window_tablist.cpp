#include "window.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

#include <cmath>

namespace aw::ui::component {

WindowTablist::WindowTablist(Window* window) : TablistBase(window) {}

void WindowTablist::Update(ObjectUpdate& update) {
    TablistBase::Update(update);
    Draw(update);
}

void WindowTablist::Draw(ObjectUpdate& update) {
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    gfx::CanvasRoundRect background(list);
    background.SetColor(update.theme->navigationBackground->value);
    background.SetRoundFactor(static_cast<float>(update.CalcDpi(6)));
    background.SetRoundCorners(true, true, false, false);
    background.Draw(bounds, true);
    for (unsigned int i = 0; i < tabs.size(); ++i) {
        if (i != activeTab) DrawTab(update, i);
    }
    DrawTab(update, activeTab);
}

void WindowTablist::DrawTab(ObjectUpdate& update, unsigned int index) {
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    Rect slot = bounds;
    const auto width = static_cast<unsigned int>(bounds.w) / static_cast<unsigned int>(tabs.size());
    slot.w = static_cast<int>(width);
    slot.x = detail::addPixels(slot.x, static_cast<int>(index * width));
    const float amount = tabAnimation[index];
    int inset = update.CalcDpi(2);
    if (index == activeTab) {
        const int delta = detail::subtractPixels(detail::subtractPixels(0, update.CalcDpi(1)), inset);
        inset = detail::subtractPixels(inset, static_cast<int>((amount - 0.5f) * static_cast<float>(delta) * -2.0f));
    }
    Rect face = slot;
    face.Margin(inset);
    if (index == activeTab) {
        auto color = update.theme->navigationShadow->value;
        color.a = static_cast<uint8_t>(static_cast<int>(color.a * amount));
        gfx::CanvasBoxShadow shadow(list);
        shadow.SetRadius(static_cast<float>(update.CalcDpi(32)));
        shadow.SetColor(color);
        shadow.DrawOutline(face);
    }
    auto fill = update.theme->navigationActive->value;
    fill.a = static_cast<uint8_t>(static_cast<int>(fill.a * amount));
    gfx::CanvasRoundRect background(list);
    background.SetColor(fill);
    background.SetRoundCorners(true, true, false, false);
    background.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    background.Draw(face, true);
    background.SetColor({255, 255, 255, static_cast<uint8_t>(static_cast<int>(amount * 50.0f))});
    background.Draw(face, false);

    auto* object = tabs[index];
    int textOffset = update.CalcDpi(8);
    if (object->GetType() == Tab::typeId) {
        auto* tab = static_cast<Tab*>(object);
        if (tab->icon) {
            gfx::CanvasRect image(list, tab->icon.Get());
            const float half = std::floor(static_cast<float>(face.h) * tab->iconScale * 0.4f);
            const float x = static_cast<float>(detail::addPixels(face.x, face.h / 2));
            const float y = static_cast<float>(detail::addPixels(face.y, face.h / 2));
            image.DrawFilled(x - half, y - half, x + half, y + half);
            textOffset = face.h;
        }
    }
    gfx::CanvasText label(list, update.resources->semiboldFont.Get());
    label.SetColor(update.theme->navigationText->value);
    label.SetText(object->name.c_str());
    label.DrawAlign(static_cast<float>(detail::addPixels(slot.x, textOffset)),
                    static_cast<float>(detail::addPixels(slot.y, slot.h / 2)),
                    gfx::CanvasTextAlign::Left, gfx::CanvasTextAlign::Center);
}

} // namespace aw::ui::component
