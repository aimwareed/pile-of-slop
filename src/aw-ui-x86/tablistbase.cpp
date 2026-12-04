#include "window_components.hpp"
#include "object.hpp"
#include "objectupdate.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <limits>

namespace aw::ui::component {

TablistBase::TablistBase(ObjectBase* parent) : owner(parent) {}
TablistBase::~TablistBase() = default;

void TablistBase::SetActiveTabObject(ObjectBase* object) {
    const auto it = std::find(tabs.begin(), tabs.end(), object);
    if (it != tabs.end()) activeTab = static_cast<unsigned int>(it - tabs.begin());
    for (unsigned int i = 0; i < tabs.size(); ++i)
        tabs[i]->SetFlag(ObjectFlag::Hidden, i != activeTab, false);
}

void TablistBase::Update(ObjectUpdate& update) {
    tabs.clear();
    for (auto* child : owner->children) {
        if (!child->GetFlag(ObjectFlag::Disabled)) tabs.push_back(child);
    }
    const auto count = static_cast<unsigned int>(tabs.size());
    if (count && activeTab >= count) activeTab = count - 1;
    if (tabAnimation.size() != count) {
        tabAnimation.resize(count);
        if (activeTab < count) tabAnimation[activeTab] = 1.0f;
    }

    constexpr auto none = std::numeric_limits<unsigned int>::max();
    auto hovered = none;
    if (bounds.IsOver(update.cursor)) {
        if (direction == TablistDirection::Horizontal) {
            hovered = count * detail::subtractPixels(update.cursor.x, bounds.x) / static_cast<unsigned int>(bounds.w);
        } else if (direction == TablistDirection::Vertical) {
            const unsigned int rowHeight = update.CalcDpi(40);
            hovered = count * detail::subtractPixels(update.cursor.y, bounds.y) / (count * rowHeight);
            if (hovered >= count) hovered = none;
        }
    }
    if (update.input->IsButtonPressed(hk::Button::Mouse1) && hovered != none) activeTab = hovered;
    for (unsigned int i = 0; i < count; ++i) {
        float& amount = tabAnimation[i];
        if (i == activeTab || i == hovered) {
            amount = std::min(update.deltaSeconds * 15.0f + amount, i == activeTab ? 1.0f : 0.5f);
        } else {
            amount = std::max(amount - update.deltaSeconds * 7.5f, 0.0f);
        }
    }
    for (unsigned int i = 0; i < count; ++i)
        tabs[i]->SetFlag(ObjectFlag::Hidden, i != activeTab, false);
    if (update.disabled) std::fill(tabAnimation.begin(), tabAnimation.end(), 0.0f);
}

} // namespace aw::ui::component
