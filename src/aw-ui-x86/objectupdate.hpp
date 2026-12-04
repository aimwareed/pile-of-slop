#pragma once

#include "coord.hpp"
#include "../aw-gfx-x86/color.hpp"

namespace aw::gfx { class RenderContext; class RenderResources; }
namespace aw::hk { class InputBase; }

namespace aw::ui {

class Context;
class Dpi;
class ObjectBase;
class ObjectMgr;
class Resources;
class ThemeTab;
class Window;

class ObjectUpdate {
public:
    Coord CalcDpi(Coord coord);
    int CalcDpi(int value);
    float CalcDpi(float value);

    // Field names inferred from Context::OnFrame and the widget update methods.
    Coord origin;
    Context* context;
    ObjectMgr* objectMgr;
    gfx::RenderContext* render;
    gfx::RenderResources* renderResources;
    hk::InputBase* input;
    Resources* resources;
    ThemeTab* theme;
    Dpi* dpi;
    Coord cursor;
    Coord originalCursor;
    float deltaSeconds, elapsedSeconds;
    Window* window;
    ObjectBase* object68;
    bool disabled;
    unsigned char state73, state74;
    Coord scroll;
};

class ObjectChildUpdate {
public:
    ObjectChildUpdate(ObjectBase* child, ObjectUpdate& update, bool clip, bool checkLock);
    ~ObjectChildUpdate();

private:
    ObjectUpdate& update;
    gfx::ColorF savedColor;
    Coord savedCursor;
    bool savedDisabled;
};

#if defined(_WIN32) && !defined(_WIN64)
static_assert(sizeof(ObjectUpdate) == 84 && sizeof(ObjectChildUpdate) == 32);
#endif

} // namespace aw::ui
