#include "stickerselect.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/font.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/objectupdate.hpp"
#include "../aw-ui-x86/resources.hpp"
#include "../aw-ui-x86/window.hpp"
#include <algorithm>
#include <cstring>

namespace aw::csgo::ui {
using aw::ui::ObjectBase;
using aw::ui::ObjectUpdate;
using aw::ui::Rect;

StickerSelect::StickerSelect(ObjectBase* parent) : Object(parent) {
    rect.w = rect.h = 32;
    search = std::make_unique<aw::ui::Editbox>(this);
    search->SetName("Search");
    search->SetDescription("Type the sticker to search.");
    search->SetRect(16, -292, 224, automatic);
    list = std::make_unique<aw::ui::Listbox>(this);
    list->SetRect(16, automatic, 224, 156);
    setButton = std::make_unique<aw::ui::Button>(this);
    setButton->SetRect(16, -50, 108, 28);
    setButton->SetName("Set");
    setButton->SetCallback(SetBtnCallback, this);
    resetButton = std::make_unique<aw::ui::Button>(this);
    resetButton->SetRect(132, -50, 108, 28);
    resetButton->SetName("Reset");
    resetButton->SetCallback(ResetBtnCallback, this);
}

int StickerSelect::GetStickerId() { return stickerId; }
bool StickerSelect::IsStickerSet() { return hasSticker; }
void StickerSelect::SetStickerId(int id) {
    stickerId = id;
    hasSticker = id != -1;
}
void StickerSelect::SetOptions(std::vector<std::string>& values) {
    options = values;
    list->SetOptions(options);
}
void StickerSelect::OnBtnCallback(bool set) {
    stickerId = -1;
    hasSticker = set;
    if (!set) return;
    if (lastSearch.empty()) {
        stickerId = static_cast<int>(list->GetSelected());
    } else {
        const auto selected = list->GetEntry(list->GetSelected());
        const auto it = std::find_if(options.begin(), options.end(), [&](const auto& option) {
            return std::strcmp(selected.c_str(), option.c_str()) == 0;
        });
        if (it != options.end()) stickerId = static_cast<int>(it - options.begin());
    }
}
void StickerSelect::SetBtnCallback(void* self) {
    if (self) static_cast<StickerSelect*>(self)->OnBtnCallback(true);
}
void StickerSelect::ResetBtnCallback(void* self) {
    if (self) static_cast<StickerSelect*>(self)->OnBtnCallback(false);
}

void StickerSelect::Update(ObjectUpdate& update) {
    const Rect box = CalcRect(update);
    const bool hovered = box.IsOver(update.cursor);
    const gfx::Color tint = hasSticker ? gfx::Color{50, 100, 38, 255} :
        hovered ? gfx::Color{255, 255, 255, 255} : gfx::Color{199, 199, 199, 199};
    auto* renderList = &update.render->GetRenderList();
    gfx::CanvasRoundRect outline(renderList);
    outline.SetColor(tint);
    outline.SetRoundFactor(update.CalcDpi(6.0f));
    outline.Draw(box, false);
    gfx::CanvasText label(renderList, update.resources->headerButtonFont.Get());
    label.SetColor(tint);
    label.SetText(name.c_str());
    label.Draw(box, gfx::CanvasTextAlign::Center);

    Rect popup{box.x, box.y + update.CalcDpi(-308), update.CalcDpi(256), update.CalcDpi(300)};
    if (update.input->IsButtonPressed(aw::hk::Button::Mouse1)) {
        if (hovered) open = true;
        else if (!popup.IsOver(update.originalCursor)) open = false;
    }
    if (open) {
        update.objectMgr->SetObjectLock(this);
        gfx::CanvasRoundRect panel(renderList);
        panel.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
        panel.SetColor({19, 19, 19, 255});
        panel.Draw(popup, true);
        panel.SetColor({255, 255, 255, 20});
        panel.Draw(popup, false);
        gfx::CanvasBoxShadow shadow(renderList);
        shadow.SetColor({0, 0, 0, 127});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(32)));
        shadow.DrawOutline(popup);

        auto query = search->GetText();
        if (query != lastSearch) {
            if (query.empty()) list->SetOptions(options);
            else {
                AnsiLower(query);
                if (query != lastSearch) {
                    std::vector<std::string> matches;
                    for (const auto& option : options) {
                        auto lower = option;
                        AnsiLower(lower);
                        if (lower.find(query) != lower.npos) matches.push_back(option);
                    }
                    list->SetOptions(matches);
                }
            }
            lastSearch = std::move(query);
        }
        const auto origin = update.origin;
        ObjectBase::Update(update);
        update.origin = origin;
        if (update.window) update.window->QueueTopmostObject({this, origin,
            gfx::Scissor(0, 0, update.render->GetScreenWidth(), update.render->GetScreenHeight())});
    } else if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
    update.origin.y += box.h;
}
} // namespace aw::csgo::ui
