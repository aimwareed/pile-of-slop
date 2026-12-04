#include "groupbox.hpp"
#include "dpi.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

namespace aw::ui {
Groupbox::Groupbox(ObjectBase* parent) : Object(parent) {}
bool Groupbox::AllowVarHelper() { return false; }

void Groupbox::Draw(ObjectUpdate& update, Rect& box) {
    auto* list = &update.render->GetRenderList();
    gfx::CanvasRoundRect background(list);
    background.SetRoundFactor(static_cast<float>(update.CalcDpi(6)));
    background.SetColor({32, 32, 32, 100});
    background.Draw(box, true);
    const int inset = update.CalcDpi(16);
    Coord pos{box.x + inset, box.y + inset};
    gfx::CanvasText title(list, update.resources->semiboldFont.Get());
    title.SetRichTextEnabled(true);
    title.SetRichFonts(update.resources->headerButtonFont.Get(), update.resources->mediumFont.Get());
    title.SetFont(update.resources->headerButtonFont.Get());
    title.SetText(name.c_str());
    if (drawTitleLine && !name.empty()) {
        Rect line{pos.x, pos.y + title.GetHeight() + update.CalcDpi(3), box.w - 4 * inset, update.CalcDpi(2)};
        gfx::CanvasRect gradient(list, nullptr);
        gradient.SetGradient({90, 95, 100, 200}, {50, 55, 60, 50}, {50, 55, 60, 0}, {50, 55, 60, 127});
        gradient.DrawFilled(line);
    }
    title.Draw(pos);
}

void Groupbox::Update(ObjectUpdate& update) {
    const int left = update.CalcDpi(16);
    const int top = update.CalcDpi(name.empty() ? 16 : 48);
    if (!fixedHeight) {
        if (!updateExtent.y) {
            const auto origin = update.origin;
            const bool disabled = update.disabled;
            auto& modulation = update.render->GetRenderList().ColorModulation();
            const auto color = modulation;
            update.cursor.MakeInvalid();
            update.disabled = true;
            modulation = {0, 0, 0, 0};
            update.origin = {origin.x + left, origin.y + top};
            ObjectBase::Update(update);
            update.origin = origin;
            update.disabled = disabled;
            modulation = color;
        }
        rect.h = update.dpi->PhysicalToVirtual(top + updateExtent.y) + 16;
    }
    Rect box = CalcRect(update);
    Draw(update, box);
    update.origin.x += left;
    update.origin.y += top;
    ObjectBase::Update(update);
    update.origin = {box.x, box.y + box.h};
}
} // namespace aw::ui
