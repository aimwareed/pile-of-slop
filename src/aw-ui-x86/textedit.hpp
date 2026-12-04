#pragma once

#include "coord.hpp"
#include "../aw-gfx-x86/color.hpp"
#include "../aw-gfx-x86/font.hpp"

#include <string_view>

namespace aw::gfx { class CanvasText; }
namespace aw::ui {
class ObjectUpdate;
namespace component {
class TextEdit {
public:
    ~TextEdit();
    void Clear();
    void SetText(std::string_view value);
    const char* GetCursorCharPtr();
    void MoveCursorHorizontal(int count);
    void MoveCursorVertical(int count);
    void Update(ObjectUpdate& update);
    // The layout and byte-based cursor follow the search and color picker editors.
    Rect bounds{Rect::Uninitialized{}};
    Coord extent;
    std::string text, hint;
    gfx::Color textColor{10, 10, 10, 255};
    gfx::ResourceRef<gfx::Font> font;
    int padding = 4;
    bool focused = false;
    float focusAmount = 0;
    unsigned int cursor = 0;
    float cursorBlink = 0;
    Coord cursorPos{-1, -1};
    int lineHeight = 0;
    int selectionStart = -1, selectionLength = 0;
    int dragStart = -1, dragEnd = -1;
    bool handledPress = false;
    Coord dragPos{-1, -1};
    bool (*onInput)(char32_t, void*) = nullptr;
    void* inputArgument = nullptr;
    void (*onDrawChar)(gfx::CanvasText*, void*) = nullptr;
    void* drawArgument = nullptr;
    int flags = 0;
protected:
    std::string* FormatText(ObjectUpdate& update, std::string& masked);
    void OnCharacterAdd(std::string_view value);
    void HandleTextInput(ObjectUpdate& update);
    void DrawGhostText(ObjectUpdate& update, Coord pos);
    void DrawTextChar(ObjectUpdate& update, gfx::CanvasText& canvas, Rect& clip, int x, int y,
                      int& right, int& bottom, char32_t cp, int space, int height);
    void UpdateTextChar(ObjectUpdate& update, Rect& clip, int start, int end, int x, int y,
                        int right, int bottom, int space, bool first, bool last, bool firstVisible, bool lastVisible);
    void DrawTextFinish(ObjectUpdate& update);
    void DrawText(ObjectUpdate& update);
private:
    void EraseSelection();
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(TextEdit) == 160);
#endif
} // namespace component
} // namespace aw::ui
