#include "textedit.hpp"
#include "objectupdate.hpp"
#include "../aw-core-x86/clipboard.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_boxshadow.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>

namespace aw::ui::component {
TextEdit::~TextEdit() = default;
void TextEdit::Clear() { text.clear(); }

void TextEdit::SetText(std::string_view value) {
    text.assign(value);
    cursor = static_cast<unsigned int>(value.size());
}

const char* TextEdit::GetCursorCharPtr() {
    return text.data() + std::min<std::size_t>(cursor, text.size());
}

void TextEdit::MoveCursorHorizontal(int count) {
    char32_t cp;
    while (count > 0 && cursor < text.size()) {
        cursor += aw::UTF8ToUTF32(text.data() + cursor, &cp);
        if (cursor >= text.size()) {
            cursor = static_cast<unsigned int>(text.size());
            cursorBlink = 0;
        }
        --count;
    }
    while (count < 0) {
        const char* end = GetCursorCharPtr();
        for (const char* p = text.data(); p < text.data() + text.size();) {
            const char* start = p;
            p += aw::UTF8ToUTF32(p, &cp);
            if (p == end) {
                cursor = static_cast<unsigned int>(start - text.data());
                cursorBlink = 0;
                break;
            }
        }
        ++count;
    }
}

void TextEdit::MoveCursorVertical(int count) {
    while (count != 0) {
        const char* current = GetCursorCharPtr();
        const char* previous = nullptr;
        const char* line = nullptr;
        const char* next = nullptr;
        char32_t cp;
        for (const char* p = text.data(); p < text.data() + text.size();) {
            p += aw::UTF8ToUTF32(p, &cp);
            if (!cp) break;
            if (cp != '\n') continue;
            previous = line;
            line = next;
            next = p;
            if (p > current) break;
        }
        if (!next || next < current) {
            previous = line;
            line = next;
            next = nullptr;
        }
        const char* dest = count > 0 ? next : previous;
        if (!line || !dest) return;
        int columns = 0;
        for (const char* p = line; p < current;) {
            p += aw::UTF8ToUTF32(p, &cp);
            if (!cp || cp == '\n') break;
            columns += cp == '\t' ? 4 : 1;
        }
        for (int col = 0; col < columns;) {
            const auto bytes = aw::UTF8ToUTF32(dest, &cp);
            if (!cp || cp == '\n') break;
            if (cp == '\t') {
                col += 3;
                if (col > columns) break;
            }
            ++col;
            dest += bytes;
        }
        cursor = static_cast<unsigned int>(dest - text.data());
        cursorBlink = 0;
        count += count > 0 ? -1 : 1;
    }
}

void TextEdit::EraseSelection() {
    if (selectionStart == -1) return;
    const auto start = static_cast<unsigned int>(selectionStart);
    if (start < text.size()) text.erase(start, selectionLength);
    if (start < cursor) cursor -= std::min(cursor - start, static_cast<unsigned int>(selectionLength));
    selectionStart = -1;
}

void TextEdit::OnCharacterAdd(std::string_view value) {
    if (value.empty()) return;
    EraseSelection();
    text.insert(std::min<std::size_t>(cursor, text.size()), value);
    cursor += static_cast<unsigned int>(value.size());
    cursorBlink = 0;
}

void TextEdit::HandleTextInput(ObjectUpdate& update) {
    auto& input = *update.input;
    constexpr unsigned int capacity = 1024;
    for (unsigned pending = std::min(capacity, input.m_charCount); pending; --pending) {
        const char32_t cp = input.m_charBuffer[(input.m_charCount - pending) % capacity];
        if (onInput && onInput(cp, inputArgument)) continue;
        switch (cp) {
        case 1:
            selectionStart = 0;
            selectionLength = static_cast<int>(text.size());
            break;
        case 3:
            if (!(flags & 4) && selectionLength > 0 && selectionStart >= 0)
                aw::nt::CopyToClipboard(std::string_view(text).substr(selectionStart, selectionLength));
            break;
        case 22: {
            std::string pasted;
            aw::nt::CopyFromClipboard(pasted);
            OnCharacterAdd(pasted);
            break;
        }
        case '\b':
            if (selectionStart != -1) {
                EraseSelection();
            } else {
                MoveCursorHorizontal(-1);
                char32_t removed;
                const auto bytes = aw::UTF8ToUTF32(GetCursorCharPtr(), &removed);
                if (cursor < text.size()) text.erase(cursor, bytes);
            }
            break;
        case '\t':
            OnCharacterAdd("\t");
            break;
        case '\r':
            if (flags & 1) OnCharacterAdd("\n");
            break;
        default:
            if (cp >= 32 && cp != 127) {
                char bytes[4];
                const auto length = aw::UTF32ToUTF8(cp, bytes);
                OnCharacterAdd({bytes, length});
            }
        }
    }
    input.ClearCharacterBuffer();
}

void TextEdit::Update(ObjectUpdate& update) {
    auto& input = *update.input;
    if (input.IsButtonPressed(hk::Button::Mouse1)) {
        focused = bounds.IsOver(update.cursor);
        if (focused) input.ClearCharacterBuffer();
        else selectionLength = 0;
    }
    if (focused) {
        cursor = std::min(cursor, static_cast<unsigned int>(text.size()));
        focusAmount = std::min(update.deltaSeconds * 15.0f + focusAmount, 1.0f);
        if (flags & 16) {
            if (!(flags & 4) && input.IsButtonDown(static_cast<hk::Button>(0x11)) &&
                input.IsButtonPressed(static_cast<hk::Button>('C')) && selectionStart != -1)
                aw::nt::CopyToClipboard({text.data() + selectionStart, static_cast<std::size_t>(selectionLength)});
        } else {
            HandleTextInput(update);
            if (input.IsButtonPressed(static_cast<hk::Button>(0x25))) MoveCursorHorizontal(-1);
            if (input.IsButtonPressed(static_cast<hk::Button>(0x27))) MoveCursorHorizontal(1);
            if (flags & 1) {
                if (input.IsButtonPressed(static_cast<hk::Button>(0x26))) MoveCursorVertical(-1);
                if (input.IsButtonPressed(static_cast<hk::Button>(0x28))) MoveCursorVertical(1);
            }
        }
        update.state73 = 1;
    } else {
        focusAmount = std::max(focusAmount - update.deltaSeconds * 7.5f, 0.125f);
    }
    if (!(flags & 2)) {
        auto* list = update.render ? &update.render->GetRenderList() : nullptr;
        gfx::CanvasBoxShadow shadow(list);
        shadow.SetColor({0, 0, 0, static_cast<uint8_t>(static_cast<int>(focusAmount * 127.0f))});
        shadow.SetRadius(static_cast<float>(update.CalcDpi(16)));
        shadow.DrawOutline(bounds);
        gfx::CanvasRoundRect face(list);
        face.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
        face.SetColor({220, 220, 220, 255});
        face.Draw(bounds, true);
        face.SetColor({255, 255, 255, 50});
        face.Draw(bounds, false);
    }
    DrawText(update);
}
} // namespace aw::ui::component
