#include "textedit.hpp"
#include "context.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_rect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace aw::ui::component {

std::string* TextEdit::FormatText(ObjectUpdate&, std::string& masked) {
    if (!(flags & 4)) return &text;
    unsigned count = aw::UTF8CharCount(text.data(), static_cast<unsigned>(text.size()));
    masked.clear();
    masked.reserve(3 * count);
    while (count--) masked.append("\xe2\x97\x8f", 3);
    return &masked;
}

void TextEdit::DrawGhostText(ObjectUpdate& update, Coord pos) {
    if (hint.empty()) return;
    gfx::CanvasText label(&update.render->GetRenderList(), font ? font.Get() : update.resources->semiboldFont.Get());
    label.SetText(hint.c_str());
    label.SetColor({127, 127, 127, 255});
    label.Draw(pos);
}

void TextEdit::DrawTextChar(ObjectUpdate& update, gfx::CanvasText& canvas, Rect& clip, int x, int y,
                            int& right, int& bottom, char32_t cp, int space, int height) {
    const int offset = canvas.m_offset;
    right = static_cast<int>(canvas.m_cursorX);
    if (cp == '\t') right += 4 * space;
    else if (cp) {
        if (auto* glyph = canvas.m_font->GetGlyph(cp)) right += glyph->advanceX;
    }
    bottom = y + height;
    if (selectionStart != -1 && offset >= selectionStart && offset < selectionStart + selectionLength &&
        x < clip.x + clip.w && y < clip.y + clip.h && right > clip.x && bottom > clip.y) {
        gfx::CanvasRect selection(&update.render->GetRenderList(), nullptr);
        selection.SetColor({120, 120, 120, 127});
        selection.DrawFilled(static_cast<float>(x), static_cast<float>(y), static_cast<float>(right), static_cast<float>(bottom));
    }
    if (onDrawChar) onDrawChar(&canvas, drawArgument);
    if (cp == '\t') {
        ++canvas.m_offset;
        canvas.m_cursorX += 4 * space;
    } else if (cp) {
        canvas.Draw(canvas.m_cursorX, canvas.m_cursorY, 1);
    } else {
        ++canvas.m_offset;
    }
    if (offset == static_cast<int>(cursor) && focused && !(flags & 16)) {
        if (std::fmod(cursorBlink, 1.0f) < 0.5f) {
            gfx::CanvasRect caret(&update.render->GetRenderList(), nullptr);
            caret.SetColor(textColor);
            caret.DrawFilled(static_cast<float>(x), static_cast<float>(y),
                             static_cast<float>(x + update.CalcDpi(1)), static_cast<float>(bottom));
        }
        cursorBlink += update.deltaSeconds;
    }
}

void TextEdit::UpdateTextChar(ObjectUpdate& update, Rect& clip, int start, int end, int x, int y,
                              int right, int bottom, int, bool first, bool last, bool firstVisible, bool lastVisible) {
    const Coord mouse = update.originalCursor;
    const bool onRow = mouse.y >= y && mouse.y < bottom;
    const bool onChar = mouse.x >= x && mouse.x < right;
    if (!handledPress && update.input->IsButtonPressed(hk::Button::Mouse1)) {
        if (!clip.IsOver(mouse)) {
            dragStart = dragEnd = -1;
            handledPress = true;
        } else if (onRow) {
            if (update.input->IsButtonDoubleClicked(hk::Button::Mouse1)) {
                selectionStart = std::min(start, static_cast<int>(text.size()) - 1);
                while (selectionStart > 0 && text[selectionStart - 1] != '\n') --selectionStart;
                selectionLength = 1;
                while (selectionStart + selectionLength < static_cast<int>(text.size()) &&
                       text[selectionStart + selectionLength] != '\n') ++selectionLength;
                handledPress = true;
            } else if (dragStart != -1) {
                dragStart = dragEnd = -1;
                handledPress = true;
            } else if (onChar || (last && mouse.x >= right)) {
                dragStart = start;
                dragEnd = -1;
                handledPress = true;
            }
        }
    }
    if (dragStart == -1 || !update.input->IsButtonDown(hk::Button::Mouse1)) return;
    int endpoint = dragEnd;
    if (onRow) {
        if (onChar) endpoint = std::max(dragEnd, start);
        else if (start < dragStart) endpoint = std::min(dragEnd, start);
        else if (mouse.x >= x || (first && mouse.x < clip.x)) endpoint = std::max(dragEnd, start);
    } else if (firstVisible && mouse.y < y) {
        endpoint = std::min(dragEnd, start);
    } else if (!firstVisible && lastVisible && mouse.y >= bottom) {
        endpoint = std::max(dragEnd, end);
    }
    if (endpoint != dragEnd) {
        dragEnd = endpoint;
        dragPos = {x, y};
    }
}

void TextEdit::DrawTextFinish(ObjectUpdate& update) {
    if (!update.input->IsButtonDown(hk::Button::Mouse1)) {
        dragStart = dragEnd = -1;
    } else if (dragStart != -1 && dragEnd != -1) {
        selectionStart = std::min(dragStart, dragEnd);
        selectionLength = std::abs(dragEnd - dragStart);
        cursor = dragEnd;
        cursorPos = dragPos;
    }
}

void TextEdit::DrawText(ObjectUpdate& update) {
    auto* face = font ? font.Get() : update.resources->semiboldFont.Get();
    const bool multiline = (flags & 1) != 0;
    const int inset = multiline ? update.CalcDpi(padding) : static_cast<unsigned>(bounds.h - face->GetHeight()) / 2;
    lineHeight = face->GetHeight() + 2 * inset;
    const auto* glyph = face->GetGlyph(' ');
    const int space = glyph ? glyph->advanceX : lineHeight / 2;
    auto& list = update.render->GetRenderList();
    gfx::CanvasText canvas(&list, face);
    const auto savedClip = list.GetScissor();
    int left = bounds.x + inset;
    const int top = bounds.y + inset;
    constexpr int allChars = std::numeric_limits<int>::max();
    if (!multiline && left + canvas.GetWidth(allChars) > bounds.x + bounds.w) {
        left = bounds.x + bounds.w - space - canvas.GetWidth(allChars);
        list.SetScissor(gfx::Scissor(bounds));
    }
    int numberX = 0, lineNumber = 0;
    if (flags & 32) {
        numberX = bounds.x + update.CalcDpi(28);
        const int gutter = update.CalcDpi(32);
        left += gutter;
        gfx::CanvasRect background(&list, nullptr);
        background.SetColor({100, 100, 100, 50});
        background.DrawFilled({bounds.x, bounds.y, gutter, bounds.h});
    }
    if (text.empty() && !focused) {
        DrawGhostText(update, {left, top});
        return;
    }
    std::string masked;
    const auto& display = *FormatText(update, masked);
    canvas.SetText(display.c_str());
    canvas.SetRichTextEnabled((flags & 8) != 0);
    const auto scissor = list.GetScissor();
    gfx::CanvasText number(&list, update.context->resources->labelFont.Get());
    number.SetColor({180, 180, 180, 150});
    canvas.SetColor(textColor);
    Rect clip;
    clip.x = std::max(bounds.x, scissor.x);
    clip.y = std::max(bounds.y, scissor.y);
    clip.w = scissor.x + scissor.w - clip.x;
    clip.h = scissor.y + scissor.h - clip.y;
    handledPress = false;
    cursorPos = {-1, -1};
    dragEnd = dragStart;
    canvas.m_cursorX = static_cast<float>(left);
    canvas.m_cursorY = static_cast<float>(top);
    bool newLine = true, firstVisible = true, lastVisible = false;
    int lastTextY = top;
    while (canvas.m_offset <= static_cast<int>(display.size())) {
        const int start = canvas.m_offset;
        char32_t cp = 0;
        const bool atEnd = start == static_cast<int>(display.size());
        const int bytes = atEnd ? 1 : aw::UTF8ToUTF32(display.data() + start, &cp);
        const int x = static_cast<int>(canvas.m_cursorX);
        const int y = static_cast<int>(canvas.m_cursorY) - inset;
        if (cp) lastTextY = y;
        else lastVisible = true;
        const bool wrap = atEnd || (multiline && (cp == '\n' || canvas.m_cursorX + space > scissor.x + scissor.w));
        const float nextY = canvas.m_cursorY + lineHeight;
        const bool hidden = nextY < scissor.y || canvas.m_cursorY > scissor.y + scissor.h;
        if (newLine) {
            if (nextY > scissor.y + scissor.h) lastVisible = true;
            if ((flags & 32) && (cp || start == static_cast<int>(cursor))) {
                if (!hidden) {
                    const auto label = std::to_string(lineNumber);
                    number.SetText(label.c_str());
                    number.DrawAlign(static_cast<float>(numberX), canvas.m_cursorY,
                                     gfx::CanvasTextAlign::Right, gfx::CanvasTextAlign::Top);
                }
                ++lineNumber;
            }
        }
        if (start == static_cast<int>(cursor)) cursorPos = {x - inset, y};
        int right, bottom;
        if (hidden) {
            right = static_cast<int>(canvas.m_cursorY);
            bottom = y + lineHeight;
            canvas.m_offset += bytes;
            if (cp) canvas.m_cursorX += (cp == '\t' ? 4 : 1) * space;
        } else {
            DrawTextChar(update, canvas, clip, x, y, right, bottom, cp, space, lineHeight);
        }
        UpdateTextChar(update, clip, start, canvas.m_offset, x, y, right, bottom, space,
                       x == left, wrap, firstVisible, lastVisible);
        firstVisible = hidden && firstVisible;
        newLine = wrap;
        if (wrap) {
            canvas.m_cursorX = static_cast<float>(left);
            canvas.m_cursorY = nextY;
        }
    }
    DrawTextFinish(update);
    extent = {bounds.w, lineHeight + lastTextY - bounds.y};
    list.SetScissor(savedClip);
}
} // namespace aw::ui::component
