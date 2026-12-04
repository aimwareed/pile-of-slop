#pragma once

#include "colorpicker.hpp"
#include "tab.hpp"

#include <memory>

namespace aw::ui {
class Groupbox;

class ThemeTab : public Tab {
public:
    explicit ThemeTab(ObjectBase* parent);
    ~ThemeTab() override;
    void Update(ObjectUpdate& update) override;
private:
    friend class Window;
    friend class Tablist;
    friend class component::WindowTablist;
    // Names follow the groups and controls passed to SetName by the constructor.
    // The destructor deletes each owned control in reverse member order.
    std::unique_ptr<Groupbox> header;
    std::unique_ptr<ColorPicker> headerBackground, headerLine, headerText;
    std::unique_ptr<Groupbox> navigation;
    std::unique_ptr<ColorPicker> navigationBackground, navigationActive, navigationShadow, navigationText;
    std::unique_ptr<Groupbox> footer;
    std::unique_ptr<ColorPicker> footerBackground, footerText;
    std::unique_ptr<Groupbox> ui;
    std::unique_ptr<ColorPicker> lowPolyBackground1, lowPolyBackground2, border;
    std::unique_ptr<Groupbox> tabList;
    std::unique_ptr<ColorPicker> tabText, activeTabText, activeTabShadow, activeTabDecorator, activeTabBackground;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(ThemeTab) == 312);
#endif
} // namespace aw::ui
