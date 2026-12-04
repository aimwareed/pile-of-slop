#include "lua_editor.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include <climits>
#include <cstring>

namespace aw::lua::ui {
// String views installed by lua_editor.obj's initializers at RVAs 0xc800 and 0xcb40.
extern const std::vector<std::string_view> LuaDenoteTokens{
    "+", "-", "*", "/", "%", "^", "#", "&", "~", "|", "<<", ">>", "//", "==", "~=", "<=", ">=",
    "<", ">", "=", "(", ")", "{", "}", "[", "]", "::", ";", ":", ",", ".", "..", "..."
};
extern const std::unordered_set<std::string_view> LuaKeywords{
    "and", "break", "do", "else", "elseif", "end", "false", "for", "function", "goto", "if", "in",
    "local", "nil", "not", "or", "repeat", "return", "then", "true", "until", "while"
};
namespace {
bool digit(char ch) { return ch >= '0' && ch <= '9'; }
}

bool LuaEditor::IsDenoteToken(const char* text) {
    if (*text == ' ' || *text == '\n' || *text == '\r' || *text == '\t') return true;
    for (auto separator : LuaDenoteTokens) {
        if (std::strncmp(text, separator.data(), separator.size()) == 0) return true;
    }
    return false;
}

void LuaEditor::OnRenderSyntax(gfx::CanvasText& canvas) {
    const int offset = canvas.m_offset;
    const char* current = canvas.m_text + offset;
    const Token previous = token;
    auto wordEnd = [&](const char* start) {
        while (*start && !IsDenoteToken(start)) ++start;
        return start;
    };
    if (token == Token::None) {
        if (std::strncmp(current, "--[[", 4) == 0) token = Token::BlockComment;
        else if (std::strncmp(current, "[[", 2) == 0) token = Token::LongString;
        else if (std::strncmp(current, "--", 2) == 0) token = Token::Comment;
        else if (*current == '"') token = Token::DoubleQuote;
        else if (*current == '\'') token = Token::SingleQuote;
        else if (offset == 0 || IsDenoteToken(current - 1)) {
            if (digit(*current)) token = Token::Number;
            else {
                const char* end = wordEnd(current);
                std::string_view word(current, end - current);
                if (LuaKeywords.contains(word)) token = Token::Keyword;
                else if (memberNames) {
                    if (memberNames->find(word) != memberNames->end()) token = Token::Function;
                    memberNames = nullptr;
                } else if (*end == '.' && end[1] != '.') {
                    if (auto it = luaContext->api.find(word); it != luaContext->api.end()) {
                        token = Token::Table;
                        memberNames = &it->second;
                    }
                } else if (auto it = luaContext->api.find("_G"); it != luaContext->api.end()
                           && it->second.find(word) != it->second.end()) {
                    token = Token::Function;
                }
            }
        }
    }

    if (IsDenoteToken(current)) {
        delimiterOffset = offset;
        completionNames = nullptr;
    }
    if (memberNames) completionNames = memberNames;
    const unsigned int cursor = edit.cursor == INT_MAX ? edit.text.size() : edit.cursor;
    if (cursor == static_cast<unsigned int>(offset)) {
        const int start = delimiterOffset > 0 ? delimiterOffset + 1 : delimiterOffset;
        if (offset >= start) {
            const std::string_view prefix(canvas.m_text + start, offset - start);
            if (prefix.size() >= 2 || completionNames) {
                if (completionNames) {
                    if (completionNames->size() < 8) {
                        completions.insert(completions.end(), completionNames->begin(), completionNames->end());
                    } else {
                        for (auto member : *completionNames) {
                            if (member.starts_with(prefix)) completions.push_back(member);
                        }
                    }
                } else {
                    if (auto it = luaContext->api.find("_G"); it != luaContext->api.end()) {
                        for (auto member : it->second) if (member.starts_with(prefix)) completions.push_back(member);
                    }
                    // The original copies each table's member set during this scan.
                    for (auto [table, members] : luaContext->api) {
                        if (table.starts_with(prefix)) completions.push_back(table);
                    }
                }
                completionPos = {static_cast<int>(canvas.m_cursorX), static_cast<int>(canvas.m_cursorY + canvas.GetHeight())};
            }
        }
    }

    constexpr gfx::Color colors[] = {
        {240, 240, 240, 255}, {87, 166, 60, 255}, {87, 166, 60, 255}, {214, 157, 133, 255},
        {214, 157, 133, 255}, {86, 156, 214, 255}, {75, 201, 176, 255}, {220, 220, 170, 255},
        {181, 206, 144, 255}, {217, 70, 108, 255}
    };
    canvas.SetColor(colors[static_cast<int>(token)]);
    if (offset <= 1 || !*current) return;
    switch (token) {
    case Token::Comment:
        if (*current == '\n') token = Token::None;
        break;
    case Token::BlockComment:
    case Token::LongString:
        if (current[-1] == ']' && *current == ']') token = Token::None;
        break;
    case Token::DoubleQuote:
    case Token::SingleQuote:
        if (*current == (token == Token::DoubleQuote ? '"' : '\'') && current[-1] != '\\' && token == previous)
            token = Token::None;
        break;
    case Token::Number:
        if (!digit(current[1]) && current[1] != 'x') token = Token::None;
        break;
    default:
        if (IsDenoteToken(current + 1)) token = Token::None;
        break;
    }
}
} // namespace aw::lua::ui
