#pragma once

#include "xmlobject.hpp"
#include "console.hpp"
#include "context.hpp"
#include "../aw-core-x86/typedobject.hpp"
#include "../aw-core-x86/xmlparser.hpp"

#include <fmt/core.h>

namespace aw::ui {
struct XMLOverrideCreator : aw::TypedObject<XMLOverrideCreator, aw::CallbackVars> {
    const char* tag;
    XMLAttributeList* attributes;
    ObjectBase* parent;
    ObjectBase* object = nullptr;
};

class XMLDocument : public XMLObject, public XMLParser {
public:
    explicit XMLDocument(ObjectBase* parent);
    void Process(std::string xml);
    template<class... Args> void PrintError(fmt::format_string<Args...> format, Args&&... args);
    void OnContent(const char* text) override;
    void OnStart(const char* tag, XMLAttributeList& attributes) override;
    void OnEnd(const char* tag) override;
private:
    ObjectBase* current = nullptr;
};

template<class... Args>
void XMLDocument::PrintError(fmt::format_string<Args...> format, Args&&... args) {
    auto message = "[XML] " + fmt::vformat(format, fmt::make_format_args(args...));
    if (auto* console = context->GetConsole()) console->Printf(message);
}

} // namespace aw::ui
