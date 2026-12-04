#pragma once
#include "object.hpp"
#include "window_components.hpp"

namespace aw::ui {
class Tablist : public Object<Tablist> {
public:
    static constexpr unsigned int typeId = 0x846f7c8f;
    explicit Tablist(ObjectBase* parent);
    bool AllowVarHelper() override;
    void Update(ObjectUpdate& update) override;
    Tablist& SetDirection(TablistDirection direction);
protected:
    void Draw(ObjectUpdate& update);
    void DrawTab(ObjectUpdate& update, unsigned int index);
    void DrawTabReset(ObjectUpdate& update, Rect& tab, unsigned int index);
private:
    friend class TabNavigationBase;
    friend class Tab;
    friend class component::WindowSearch;
    component::TablistBase tabList;
    Coord childSize;
    unsigned int menuTab = 0;
    bool menuOpen = false;
    float menuAmount = 0, menuHover[2]{};
};
} // namespace aw::ui
