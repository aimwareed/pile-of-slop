#include "tablist.hpp"
#include "objectupdate.hpp"
#include "objectmgr.hpp"
#include "popup.hpp"
#include "resources.hpp"
#include "themetab.hpp"
#include "../aw-core-x86/clipboard.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-hk-x86/inputbase.hpp"

namespace aw::ui {
Tablist::Tablist(ObjectBase* parent) : Object(parent), tabList(this) {}
bool Tablist::AllowVarHelper() { return false; }

Tablist& Tablist::SetDirection(TablistDirection direction) {
    tabList.direction = direction;
    return *this;
}

void Tablist::Update(ObjectUpdate& update) {
    const Rect box = CalcRect(update);
    tabList.bounds = box;
    tabList.Update(update);
    Draw(update);
    if (tabList.direction == TablistDirection::Horizontal) update.origin.y = detail::addPixels(update.origin.y, box.h);
    if (tabList.direction == TablistDirection::Vertical) update.origin.x = detail::addPixels(update.origin.x, box.w);
    ObjectBase::Update(update);
}

void Tablist::Draw(ObjectUpdate& update) {
    gfx::CanvasRect panel(&update.render->GetRenderList(), nullptr);
    panel.SetColor({32, 32, 32, 100});
    panel.DrawFilled(tabList.bounds);
    for (unsigned i = 0; i < children.size(); ++i)
        if (i != tabList.activeTab) DrawTab(update, i);
    if (tabList.activeTab < children.size()) DrawTab(update, tabList.activeTab);
}

void Tablist::DrawTab(ObjectUpdate& update, unsigned int index) {
    Rect tab = tabList.bounds;
    if (tabList.direction == TablistDirection::Horizontal) {
        tab.w = static_cast<unsigned>(rect.w) / static_cast<unsigned>(children.size());
        tab.x += index * tab.w;
    } else if (tabList.direction == TablistDirection::Vertical) {
        tab.h = update.CalcDpi(32);
        tab.y += index * (tab.h + update.CalcDpi(8));
    }
    auto& list = update.render->GetRenderList();
    auto& theme = *update.theme;
    float amount = index < tabList.tabAnimation.size() ? tabList.tabAnimation[index] : 0;
    if (menuOpen && menuTab == index) amount = std::max(0.35f, amount);
    const bool active = tabList.activeTab == index && !update.disabled;
    if (active) {
        auto color = theme.activeTabShadow->value;
        color.a = static_cast<uint8_t>(color.a * amount);
        gfx::CanvasBoxShadow shadow(&list);
        shadow.SetRadius(static_cast<float>(update.CalcDpi(32)));
        shadow.SetColor(color);
        shadow.DrawOutline(tab);
    }
    auto color = theme.activeTabBackground->value;
    color.a = static_cast<uint8_t>(color.a * amount);
    gfx::CanvasRect fill(&list, nullptr);
    fill.SetColor(color);
    fill.DrawFilled(tab);
    fill.SetColor({255, 255, 255, static_cast<uint8_t>(15.0f * amount)});
    fill.DrawOutline(tab, 1);
    gfx::CanvasText text(&list, update.resources->semiboldFont.Get());
    text.SetText(children[index]->name.c_str());
    text.SetColor(active ? theme.activeTabText->value : theme.tabText->value);
    if (active) {
        Rect bar = tab;
        bar.w = update.CalcDpi(4);
        gfx::CanvasRect stripe(&list, nullptr);
        stripe.SetColor(theme.activeTabDecorator->value);
        stripe.DrawFilled(bar);
        stripe.SetColor({255, 255, 255, 15});
        stripe.DrawOutline(bar, 1);
    }
    if (tabList.direction == TablistDirection::Vertical) text.Draw(tab, gfx::CanvasTextAlign::Left);
    else if (tabList.direction == TablistDirection::Horizontal)
        text.DrawAlign({tab.x + tab.w / 2, tab.y}, gfx::CanvasTextAlign::Center, gfx::CanvasTextAlign::Center);
    DrawTabReset(update, tab, index);
}

void Tablist::DrawTabReset(ObjectUpdate& update, Rect& tab, unsigned int index) {
    if (update.disabled) {
        menuOpen = false;
        return;
    }
    auto close = [&] {
        if (update.objectMgr->locked == this) update.objectMgr->SetObjectLock(nullptr);
        menuOpen = false;
    };
    if (menuOpen && update.objectMgr->locked != this) menuOpen = false;
    if (update.input->IsButtonPressed(hk::Button::Mouse2)) {
        if (tab.IsOver(update.cursor) && (!menuOpen || menuTab != index)) {
            menuOpen = true;
            menuTab = index;
            update.objectMgr->SetObjectLock(this);
        } else if (menuTab == index) close();
    }
    static std::vector<std::string> options{"Export", "Reset"};
    if (menuTab != index) return;
    const auto rowCount = static_cast<int>(options.size());
    const int rowHeight = update.CalcDpi(24);
    const int width = update.CalcDpi(80);
    Rect popup{tab.x - width - update.CalcDpi(4), tab.y, width, rowHeight * rowCount};
    if (menuOpen && update.input->IsButtonPressed(hk::Button::Mouse1)) {
        if (popup.IsOver(update.cursor)) {
            const auto action = (update.cursor.y - popup.y) / rowHeight;
            auto* target = children[index];
            if (target && action == 0) aw::nt::CopyToClipboard(target->SaveToCommand(true));
            if (target && action == 1) target->ResetChildren();
        }
        close();
    }
    menuAmount = menuOpen ? std::min(1.0f, menuAmount + update.deltaSeconds * 15.0f)
                          : std::max(0.0f, menuAmount - update.deltaSeconds * 7.5f);
    if (!menuOpen && menuAmount <= 0) {
        menuHover[0] = menuHover[1] = 0;
        return;
    }
    detail::drawPopup(update, popup, menuAmount, popup.x + popup.w, [&] {
        for (int i = 0; i < rowCount; ++i) {
            Rect row{popup.x, popup.y + i * rowHeight, width, rowHeight};
            detail::drawMenuRow(update, row, menuHover[i], options[i].c_str(), update.resources->labelFont.Get(),
                                {255, 255, 255, 255});
        }
    });
}
} // namespace aw::ui
