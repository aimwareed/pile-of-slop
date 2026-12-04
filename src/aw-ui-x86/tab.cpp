#include "tab.hpp"
#include "objectupdate.hpp"
#include "tablist.hpp"
#include "window.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"

namespace aw::ui {
Tab::Tab(ObjectBase* parent) : Object(parent) {
    if (parent->GetType() == Window::typeId) {
        auto* window = static_cast<Window*>(parent);
        if (!window->headerTabs) window->headerTabs = std::make_unique<component::WindowTablist>(window);
        const auto& bounds = window->GetRect();
        rect = {0, 0, bounds.w, detail::subtractPixels(bounds.h, window->CalcTakenHeight())};
    }
    if (parent->GetType() == Tablist::typeId) {
        const auto size = static_cast<Tablist*>(parent)->childSize;
        rect = {0, 0, size.x, size.y};
    }
}

Tab::~Tab() = default;
bool Tab::AllowVarHelper() { return false; }
Tab& Tab::SetIcon(gfx::ResourceRef<gfx::Texture> texture, float scale) {
    icon = texture;
    iconScale = scale;
    return *this;
}

void Tab::Update(ObjectUpdate& update) {
    if (!scrollEnabled) {
        ObjectBase::Update(update);
        return;
    }
    const Rect content{update.origin.x, update.origin.y, updateExtent.x, detail::addPixels(updateExtent.y, update.CalcDpi(16))};
    Rect bounds = CalcRect(update);
    if (!update.cursor.IsInvalid()) {
        scroll.SetRect(bounds, content);
        scroll.minimumOverflow = update.CalcDpi(16);
        scroll.Update(update);
    }
    const Coord previous = update.scroll;
    update.scroll = scroll.offset;
    update.origin.x = detail::addPixels(update.origin.x, scroll.offset.x);
    update.origin.y = detail::addPixels(update.origin.y, scroll.offset.y);
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(bounds));
    ObjectBase::Update(update);
    update.scroll = previous;
}
} // namespace aw::ui
