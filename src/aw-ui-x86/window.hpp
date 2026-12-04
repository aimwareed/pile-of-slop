#pragma once
namespace aw::lua::ui { class LuaEditor; }
namespace aw::csgo::ui { class SpectatorWindow; class MainWindow; class RadarWindow; }
namespace devldr { class DesktopControlPanel; class DesktopUi; }

#include "object.hpp"
#include "window_components.hpp"
#include "../aw-gfx-x86/common.hpp"

#include <cstdint>
#include <deque>
#include <memory>

namespace aw::ui {
class WindowUpdate;
class Window;

// Field names inferred from the header drawing and deferred child update.
struct WindowHeaderButton {
    WindowHeaderButton() = default;
    WindowHeaderButton(const WindowHeaderButton&);
    // Vector growth at the end copies existing buttons in the original.
    WindowHeaderButton(WindowHeaderButton&&) noexcept(false);
    WindowHeaderButton& operator=(const WindowHeaderButton&) = default;
    WindowHeaderButton& operator=(WindowHeaderButton&&) = default;

    std::string label;
    gfx::ResourceRef<gfx::Texture> icon;
    int iconSize, width;
    float hover;
    void (*callback)(Window*);
};

struct WindowTopmostObject {
    ObjectBase* object;
    Coord origin;
    gfx::Scissor scissor;
};

void WindowCloseExitCallback(Window* window);
void WindowRemoveExitCallback(Window* window);
WindowHeaderButton WindowExitButton(Window* window, void (*callback)(Window*));

class Window : public Object<Window> {
public:
    static constexpr unsigned int typeId = 0xf4dd5a48;
    explicit Window(Context* context);
    explicit Window(ObjectBase* parent);
    ~Window() override;
    void Update(ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view value) override;
    void Reset() override;
    bool AllowVarHelper() override;
    virtual void UpdateWindow(WindowUpdate& update);
    virtual void OnResize();
    int CalcTakenHeight();
    int GetHeaderHeight();
    int GetFooterHeight();
    void HighlightObject(ObjectBase* object, float time);
    void AddHeaderButton(const WindowHeaderButton& button);
    void UpdateHeaderButtons(WindowUpdate& frame);
    void EnableSearchbar();
    void DrawVarHelper(ObjectUpdate& update);
    void QueueTopmostObject(const WindowTopmostObject& object);
    void SetIcon(gfx::ResourceRef<gfx::Texture> texture, float scale);
    void SetFooterLeft(const char* text);
    void SetFooterRight(const char* text);
    bool IsActive() const { return open; }
    void SetActive(bool active) { open = active; }
    void SetOpenKey(hk::Button button);
    void PreUpdateObject(ObjectBase* object, ObjectUpdate& update);
    void PostUpdateObject(ObjectBase* object, ObjectUpdate& update, Rect& rect);
protected:
    void DrawFooter(WindowUpdate& frame);
    void DrawHeader(WindowUpdate& frame);
    void HandleMovement(ObjectUpdate& update);
private:
    friend class ::devldr::DesktopUi;
    friend class ::devldr::DesktopControlPanel;
    friend class ActiveBindsWindow;
    friend class aw::csgo::ui::SpectatorWindow;
    friend class aw::csgo::ui::RadarWindow;
    friend class aw::csgo::ui::MainWindow;
    friend class aw::lua::ui::LuaEditor;
    friend class MessageBox;
    friend class Console;
    friend class ObjectMgr;
    friend class Context;
    friend class WindowUpdate;
    friend class Tab;
    friend class component::WindowSearch;
    friend void WindowCloseExitCallback(Window*);
    friend WindowHeaderButton WindowExitButton(Window*, void (*)(Window*));
    // Inferred from hit testing, the toggle key and the fade in Window::Update.
    bool open = false;
    float fade = 0;
    hk::Button toggleButton{};
    bool movementDisabled = false;
    bool roundedCorners = true;
    bool showHeader = true, showFooter = true, showBackground = true, showOutline = true, showShadow = true;
    int headerHeight = -1;
    std::vector<WindowHeaderButton> headerButtons;
    bool dragging = false;
    Coord dragOffset;
    bool resizing = false, resizable = false;
    Coord minimumSize{128, 128};
    std::string footerLeft, footerRight;
    gfx::ResourceRef<gfx::Texture> icon;
    float iconScale = 1;
    component::LowPolyBackground background;
    std::unique_ptr<component::WindowSearch> search;
    std::unique_ptr<component::WindowTablist> headerTabs;
    int tabRightPadding = 0;
    std::deque<WindowTopmostObject> topmostObjects;
    ObjectBase* highlighted = nullptr;
    float highlightTime = 0;
    bool helperOpen = false, capturingBind = false, helperJustOpened = false;
    float helperAmount = 0;
    // Initialized at the first secondary click.
    Rect helperAnchor{Rect::Uninitialized{}};
    ObjectBase* helperObject = nullptr;
    int helperAction = 0;
    hk::Button helperKey;
    std::string bindValues[2];
    int bindValueCount = 0;
    float helperHover[4]{};
};

class WindowUpdate {
public:
    WindowUpdate(Window* window, ObjectUpdate& update);

    ObjectUpdate& update;
    Rect bounds, header, body, footer;
    int headerLeftOffset, headerRightOffset;
    float radius;
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(WindowHeaderButton) == 44 && sizeof(WindowTopmostObject) == 28);
static_assert(sizeof(Window) == 480 && sizeof(WindowUpdate) == 80);
#endif
} // namespace aw::ui
