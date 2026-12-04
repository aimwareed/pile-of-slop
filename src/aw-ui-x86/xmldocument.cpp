#include "xmldocument.hpp"
#include "console.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "text.hpp"
#include "../aw-core-x86/modulesystem.hpp"

#include <fmt/core.h>

namespace aw::ui {
XMLDocument::XMLDocument(ObjectBase* parent) : XMLObject(parent) {}

void XMLDocument::Process(std::string xml) {
    DeleteAllChildren();
    current = this;
    XMLParser::Process(xml.data());
}

void XMLDocument::OnContent(const char* text) {
    if (current->GetType() == Text::typeId) static_cast<Text*>(current)->editor.SetText(text);
}

void XMLDocument::OnEnd(const char*) {
    if (current == this) {
        PrintError("Element tree past root object");
    } else current = current->parent;
}

void XMLDocument::OnStart(const char* tag, XMLAttributeList& attributes) {
    XMLOverrideCreator event;
    event.tag = tag;
    event.attributes = &attributes;
    event.parent = current;
    aw::GetModuleSystem()->RunCallbacks(event);
    auto* object = event.object;
    if (!object) {
        auto& factories = ObjectList();
        auto found = factories.find(tag);
        if (found != factories.end()) object = found->second(current);
    }
    if (!object) {
        PrintError("Element \"{}\" not valid\n", tag);
        return;
    }
    if (object->GetType() == Window::typeId) static_cast<Window*>(object)->SetActive(true);
    auto& setters = AttribList();
    for (int i = 0; i < attributes.count; ++i) {
        auto& attribute = attributes.items[i];
        if (!attribute.name) continue;
        auto found = setters.find(attribute.name);
        if (found == setters.end()) {
            PrintError("Attribute \"{}\" not valid\n", attribute.name);
        } else {
            for (auto apply : found->second) apply(object, attribute.value);
        }
    }
    context->objectMgr->RegisterObject(object, false);
    current = object;
}
} // namespace aw::ui
