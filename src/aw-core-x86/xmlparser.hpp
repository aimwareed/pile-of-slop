#pragma once

namespace aw {

struct XMLAttribute {
    const char* name = nullptr;
    const char* value = nullptr;
};

class XMLAttributeList {
public:
    XMLAttribute* Find(const char* name);

    XMLAttribute items[128]{};
    int count = 0;
};

class XMLParser {
public:
    virtual void OnStart(const char* tag, XMLAttributeList& attribs) = 0;
    virtual void OnEnd(const char* tag) = 0;
    virtual void OnContent(const char* content) = 0;

    void Process(char* xml);

protected:
    ~XMLParser() = default;
    void ProcessElement(char* element);
};

} // namespace aw
