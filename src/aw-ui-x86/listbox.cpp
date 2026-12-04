#include "listbox.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "window.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <utility>

namespace aw::ui {
// Append and resize copy the existing rows when the vector grows.
ListboxEntry::ListboxEntry(ListboxEntry&& other)
    : name(std::move(other.name)), texture(std::move(other.texture)) {}

Listbox::Listbox(ObjectBase* parent) : Object(parent) {}
Listbox::~Listbox() = default;
std::string Listbox::GetEntry(unsigned int index) {
    return index < entries.size() ? entries[index].name : std::string{};
}
bool Listbox::AllowVarHelper() { return false; }
void Listbox::Clear() { entries.clear(); }

void Listbox::AddEntry(const std::string& name, gfx::ResourceRef<gfx::Texture> texture) {
    entries.push_back({name, texture});
}

void Listbox::SetOptions(const std::vector<std::string>& values) {
    entries.resize(values.size());
    for (std::size_t i = 0; i < values.size(); ++i) entries[i].name = values[i];
}

void ListboxDefaultFormatFn(Listbox* list, unsigned int index, std::string& label) {
    label.insert(0, index == list->selected ? "\xff\x02\xfc\x0c\x06\xff\xff\x01\x02" : "\xff\x02\xff\xff\xff\xff");
}

void Listbox::Update(ObjectUpdate& update) {
    Rect box = CalcRect(update);
    const int height = update.CalcDpi(24);
    int count = static_cast<int>(entries.size());
    if (filter) {
        count = 0;
        for (unsigned i = 0; i < entries.size(); ++i)
            if (filter(this, i)) ++count;
    }
    scroll.SetRect(box, {box.x, box.y, box.w, height * count});
    scroll.Update(update);
    auto* list = &update.render->GetRenderList();
    gfx::CanvasRoundRect background(list);
    background.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
    background.SetColor({32, 32, 32, 128});
    background.Draw(box, true);
    auto clip = gfx::Scissor(box);
    if (scroll.IsScrollShown()) clip.w -= update.CalcDpi(16);
    gfx::AutoScissorScope scope(update.render, clip);
    if (box.IsOver(update.cursor) && update.objectMgr->hoveredWindow == update.window) {
        update.objectMgr->SetObjectLock(this);
        holdingLock = true;
    } else if (holdingLock) {
        if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
        holdingLock = false;
    }
    if (selected >= entries.size()) selected = entries.empty() ? 0 : static_cast<unsigned>(entries.size() - 1);
    box.w = clip.w;
    int y = box.y + scroll.offset.y;
    for (unsigned i = 0; i < entries.size(); ++i) {
        if (filter && !filter(this, i)) continue;
        Rect row{box.x + scroll.offset.x, y, box.w, height};
        y += height;
        const bool over = box.IsOver({row.x, row.y}) && row.IsOver(update.cursor);
        if (over && update.input->IsButtonPressed(hk::Button::Mouse1) && (!onSelect || onSelect(this, i)))
            selected = i;
        if (selected == i || over) {
            gfx::CanvasRoundRect highlight(list);
            highlight.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
            highlight.SetColor({200, 200, 200, static_cast<uint8_t>(selected == i ? 30 : 10)});
            highlight.Draw(row, true);
        }
        Rect icon = row;
        if (entries[i].texture) {
            icon.w = height;
            row.x += height - update.CalcDpi(6);
            row.w -= height;
        }
        gfx::CanvasText caption(list, update.resources->mediumFont.Get());
        auto label = entries[i].name;
        if (format) {
            format(this, i, label);
            caption.SetRichTextEnabled(true);
            caption.SetRichFonts(update.resources->headerButtonFont.Get(), update.resources->mediumFont.Get());
        }
        caption.SetText(label.c_str());
        std::size_t spaces = 0;
        while (spaces < label.size() && label[spaces] == ' ') ++spaces;
        const int indent = caption.GetWidth(static_cast<int>(spaces));
        caption.Draw(row, gfx::CanvasTextAlign::Left);
        if (entries[i].texture) {
            icon.x += indent + update.CalcDpi(3);
            gfx::CanvasRect image(list, entries[i].texture.Get());
            image.SetColor({255, 255, 255, 255});
            image.DrawFilled(icon);
        }
    }
    update.origin.y += box.h;
}
} // namespace aw::ui
