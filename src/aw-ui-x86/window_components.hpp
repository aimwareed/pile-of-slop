#pragma once
namespace aw::csgo::ui { class MainWindow; }

#include "coord.hpp"
#include "scroll.hpp"
#include "textedit.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-gfx-x86/font.hpp"

namespace aw::ui {
class ObjectBase;
class ObjectUpdate;
class Window;
class Tablist;
enum class TablistDirection { Horizontal, Vertical };

namespace component {

// Member names are inferred from LowPolyBackground::Update's grid generation.
struct LowPolyBackgroundPoint {
    float elapsed, duration, x, y, velocityX, velocityY;
};

class LowPolyBackground {
public:
    void Update(ObjectUpdate& update, Rect& bounds, const gfx::Color& first, const gfx::Color& second);
private:
    std::vector<LowPolyBackgroundPoint> points;
    int columns = 0, rows = 0;
    float cellWidth = 0, cellHeight = 0;
    int width = 0, height = 0;
    aw::SimpleRandomBase<aw::SimpleRandomBase64> random;
};

class TablistBase {
public:
    explicit TablistBase(ObjectBase* parent);
    ~TablistBase();
    void SetActiveTabObject(ObjectBase* object);
    void Update(ObjectUpdate& update);
protected:
    friend class aw::ui::Window;
    friend class aw::ui::Tablist;
    ObjectBase* owner;
    Rect bounds{Rect::Uninitialized{}};
    TablistDirection direction = TablistDirection::Horizontal;
    unsigned int activeTab = 0;
    std::vector<float> tabAnimation;
    std::vector<ObjectBase*> tabs;
};

class WindowTablist : public TablistBase {
public:
    explicit WindowTablist(Window* window);
    void Update(ObjectUpdate& update);
protected:
    void Draw(ObjectUpdate& update);
    void DrawTab(ObjectUpdate& update, unsigned int index);
};

class WindowSearch {
public:
    explicit WindowSearch(Window* window);
    void Update(ObjectUpdate& update);
    void PostUpdate(ObjectUpdate& update);
protected:
    bool CompareString(std::string_view label, std::string_view query);
    std::string ConstructObjectPath(ObjectBase* object);
    void FoundObject(ObjectBase* object);
    void SearchObjects(std::string_view query, ObjectBase* object);
private:
    friend class aw::ui::Window;
    friend class aw::csgo::ui::MainWindow;
    Window* owner;
    // The embedded text editor starts at byte 4. Its two strings and font
    // are released after the search-result vector and previous query.
    TextEdit editor;
    std::string previousQuery;
    std::vector<ObjectBase*> results;
    Scroll scroll;
    float textScroll = 0;
    int hoveredResult = -1;
};

#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(LowPolyBackgroundPoint) == 24 && sizeof(LowPolyBackground) == 64);
static_assert(sizeof(WindowSearch) == 264 && sizeof(WindowTablist) == 52);
#endif
} // namespace component
} // namespace aw::ui
