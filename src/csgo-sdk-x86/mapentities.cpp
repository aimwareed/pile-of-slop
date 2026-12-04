#include "mapentities.hpp"

#include <cstring>

namespace aw::csgo::sdk {
namespace {

bool punctuation(char ch) {
    return ch == '{' || ch == '}' || ch == '(' || ch == ')' || ch == '\'';
}

}

const char* MapEntity_ParseToken(const char* text, char* token) {
    token[0] = '\0';
    if (!text) return nullptr;
    for (;;) {
        while (*text && static_cast<signed char>(*text) <= ' ') ++text;
        if (!*text) return nullptr;
        if (text[0] != '/' || text[1] != '/') break;
        while (*text && *text != '\n') ++text;
    }

    if (punctuation(*text)) {
        token[0] = *text++;
        token[1] = '\0';
        return text;
    }

    const bool quoted = *text == '"';
    if (quoted) ++text;
    int length = 0;
    while (*text) {
        if (quoted) {
            if (*text == '"') {
                ++text;
                break;
            }
        } else if (static_cast<signed char>(*text) <= ' ' || punctuation(*text)) {
            break;
        }
        if (length < MapEntityTokenSize - 1) token[length++] = *text;
        ++text;
    }
    token[length] = '\0';
    return text;
}

const char* MapEntity_SkipToNextEntity(const char* text, char* token) {
    int depth = 1; // The opening brace has already been consumed.
    while (text) {
        text = MapEntity_ParseToken(text, token);
        if (std::strcmp(token, "{") == 0) ++depth;
        if (std::strcmp(token, "}") == 0 && --depth == 0) return text;
    }
    return nullptr;
}

const char* CEntityMapData::CurrentBufferPosition() { return cursor_; }

bool CEntityMapData::GetFirstKey(char* key, char* value) {
    cursor_ = start_;
    return GetNextKey(key, value);
}

bool CEntityMapData::GetNextKey(char* key, char* value) {
    char token[MapEntityTokenSize];
    const char* beforeKey = cursor_;
    cursor_ = MapEntity_ParseToken(cursor_, token);
    if (token[0] == '}') {
        cursor_ = beforeKey;
        return false;
    }
    if (!cursor_) return false;
    std::size_t length = std::strlen(token);
    while (length && token[length - 1] == ' ') token[--length] = '\0';
    std::strncpy(key, token, MapEntityTokenSize);
    cursor_ = MapEntity_ParseToken(cursor_, token);
    if (!cursor_ || token[0] == '}') return false;
    std::strncpy(value, token, MapEntityTokenSize);
    return true;
}

}
