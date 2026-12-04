#include "editbox.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

namespace aw::ui {
Editbox::Editbox(ObjectBase* parent) : Object(parent) { rect.h = 40; }

void Editbox::Load(std::string_view value) {
    if (value.size() >= 2 && value.front() == '"' && value.back() == '"')
        value = value.substr(1, value.size() - 2);
    editor.SetText(value);
}

std::string Editbox::Save() { return '"' + editor.text + '"'; }
void Editbox::Reset() { editor.SetText(""); }

void Editbox::Update(ObjectUpdate& update) {
    EditboxUpdate frame{update, CalcRect(update)};
    UpdateAndDraw(frame);
}

void Editbox::UpdateAndDraw(EditboxUpdate& frame) {
    auto& update = frame.update;
    Rect box = frame.bounds;
    if (!name.empty()) {
        auto* list = &update.render->GetRenderList();
        Coord pos{box.x, box.y};
        gfx::CanvasText title(list, update.resources->semiboldFont.Get());
        title.SetText(name.c_str());
        title.Draw(pos);
        if (!description.empty()) {
            pos.y += update.CalcDpi(8) + title.GetHeight();
            gfx::CanvasText detail(list, update.resources->labelFont.Get());
            detail.SetText(description.c_str());
            detail.SetColor({160, 160, 160, 255});
            detail.Draw(pos);
        }
        box.h = update.CalcDpi(rect.h / 2);
        box.y += box.h;
    }
    const int extra = description.empty() ? 0 : update.CalcDpi(14);
    box.y += extra;
    editor.bounds = box;
    editor.Update(update);
    update.origin = {frame.bounds.x, frame.bounds.y + frame.bounds.h + extra};
}
} // namespace aw::ui
