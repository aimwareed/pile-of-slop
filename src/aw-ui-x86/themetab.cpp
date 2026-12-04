#include "themetab.hpp"
#include "groupbox.hpp"

namespace aw::ui {
ThemeTab::ThemeTab(ObjectBase* parent) : Tab(parent) {
    SetName("Theme", "theme");
    auto group = [&](const char* title, const char* key, int x, int y) {
        auto box = std::make_unique<Groupbox>(this);
        box->SetName(title, key);
        box->SetRect(x, y, 296, automatic);
        return box;
    };
    auto picker = [](Groupbox* owner, const char* title, const char* key, gfx::Color color) {
        auto control = std::make_unique<ColorPicker>(owner);
        control->SetName(title, key);
        control->SetValue(color);
        control->SetDefault();
        return control;
    };

    header = group("Window Header", "header", 16, 16);
    headerBackground = picker(header.get(), "Background", "bg", {200, 40, 40, 255});
    headerLine = picker(header.get(), "Line", "line", {220, 60, 40, 255});
    headerText = picker(header.get(), "Text", "text", {255, 255, 255, 255});

    navigation = group("Navigation", "nav", 16, automatic);
    navigationBackground = picker(navigation.get(), "Background", "bg", {170, 30, 30, 255});
    navigationActive = picker(navigation.get(), "Active", "active", {220, 60, 40, 255});
    navigationShadow = picker(navigation.get(), "Active Shadow", "shadow", {0, 0, 0, 127});
    navigationText = picker(navigation.get(), "Text", "text", {255, 255, 255, 255});

    footer = group("Window Footer", "footer", 16, automatic);
    footerBackground = picker(footer.get(), "Background", "bg", {200, 40, 40, 255});
    footerText = picker(footer.get(), "Text", "text", {255, 255, 255, 255});

    ui = group("UI", "ui2", 328, 16);
    lowPolyBackground1 = picker(ui.get(), "Background #1", "lowpoly1", {0, 0, 0, 224});
    lowPolyBackground2 = picker(ui.get(), "Background #2", "lowpoly2", {18, 18, 18, 255});
    border = picker(ui.get(), "Border", "border", {255, 255, 255, 50});

    tabList = group("Tab List", "tablist", 328, automatic);
    tabText = picker(tabList.get(), "Text", "text", {255, 255, 255, 255});
    activeTabText = picker(tabList.get(), "Text Active", "text2", {252, 12, 6, 255});
    activeTabShadow = picker(tabList.get(), "Active Shadow", "shadow", {0, 0, 0, 127});
    activeTabDecorator = picker(tabList.get(), "Tab Active Decorator", "tabdecorator", {220, 40, 20, 255});
    activeTabBackground = picker(tabList.get(), "Tab Active Background", "tabactivebg", {50, 50, 50, 255});
}

ThemeTab::~ThemeTab() = default;
void ThemeTab::Update(ObjectUpdate& update) { Tab::Update(update); }
} // namespace aw::ui
