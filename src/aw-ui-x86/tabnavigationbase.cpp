#include "tabnavigationbase.hpp"
#include "window.hpp"

namespace aw::ui {
bool TabNavigationBase::IsMasterActive() { return IsMasterEnabled(); }

TabNavigationBase::TabNavigationBase(ObjectBase* parent) : Tab(parent) {
    scrollEnabled = false;
    int height = parent->GetRect().h;
    if (parent->GetType() == Window::typeId) height -= static_cast<Window*>(parent)->CalcTakenHeight();
    SetRect(0, 0, 160, height);
    navigation = std::make_unique<Tablist>(this);
    navigation->SetRect(rect);
    navigation->SetDirection(TablistDirection::Vertical);
    navigation->childSize = {parent->GetRect().w - 160, height};
}
TabNavigationBase::~TabNavigationBase() = default;

void TabNavigationBase::AddMasterSwitch() {
    master = std::make_unique<Checkbox>(this);
    master->SetName("Master Switch", "master");
    master->SetRect(16, rect.h - 34, rect.w - 32, 24);
    master->button.style = 1;
}
void TabNavigationBase::Update(ObjectUpdate& update) {
    if (master) navigation->SetFlag(ObjectFlag::Disabled, !master->button.checked, false);
    Tab::Update(update);
}
} // namespace aw::ui
