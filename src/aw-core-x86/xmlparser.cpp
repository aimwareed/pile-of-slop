#include "xmlparser.hpp"

#include <cstring>

namespace aw {

XMLAttribute* XMLAttributeList::Find(const char* name) {
    for (int i = 0; i < count; ++i) {
        if (std::strcmp(items[i].name, name) == 0) {
            return &items[i];
        }
    }
    return nullptr;
}

void XMLParser::Process(char* xml) {
    char* cur = xml;
    char* start = xml;
    bool expectingOpen = true;

    while (*cur != '\0') {
        if (*cur == '<') {
            if (expectingOpen) {
                *cur = '\0';
                char* nextStart = cur + 1;
                char* trimmed = start;
                while (*trimmed == ' ' || *trimmed == '\r' || *trimmed == '\n' || *trimmed == '\t') {
                    ++trimmed;
                }
                if (*trimmed != '\0') {
                    OnContent(trimmed);
                }
                start = nextStart;
                expectingOpen = false;
                cur = nextStart;
                continue;
            }
        } else if (*cur == '>' && !expectingOpen) {
            *cur = '\0';
            ProcessElement(start);
            ++cur;
            expectingOpen = true;
            start = cur;
            continue;
        }
        ++cur;
    }
}

void XMLParser::ProcessElement(char* element) {
    while (*element == ' ') {
        ++element;
    }

    const bool isClosing = (*element == '/');
    const bool hasOpen = !isClosing;
    char* tag = isClosing ? (element + 1) : element;
    const char first = *tag;
    if (first == '\0' || first == '?' || first == '!') {
        return;
    }

    char* p = tag;
    while (*p != '\0' && *p != ' ') {
        ++p;
    }
    if (*p == ' ') {
        *p++ = '\0';
    }

    XMLAttributeList attribs{};
    bool hasClose = isClosing;

    if (!isClosing) {
        while (*p != '\0') {
            while (*p == ' ') {
                ++p;
            }
            if (*p == '\0') {
                break;
            }
            if (*p == '/') {
                hasClose = true;
                break;
            }

            const char* attrName = p;
            while (*p != '\0' && *p != ' ' && *p != '=') {
                ++p;
            }
            if (*p == '\0') {
                break;
            }
            *p++ = '\0';

            while (*p != '\0' && *p != '"' && *p != '\'' && *p != '[') {
                ++p;
            }
            if (*p == '\0') {
                break;
            }

            const char openQuote = *p++;
            const char closeQuote = (openQuote == '[') ? ']' : openQuote;
            const char* attrVal = p;
            while (*p != '\0' && *p != closeQuote) {
                ++p;
            }
            if (*p == closeQuote) {
                *p++ = '\0';
            }

            if (attrName && attrVal && attribs.count < 128) {
                attribs.items[attribs.count++] = {attrName, attrVal};
            }
        }
    }

    if (hasOpen) {
        OnStart(tag, attribs);
    }
    if (hasClose) {
        OnEnd(tag);
    }
}

} // namespace aw
