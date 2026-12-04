#pragma once

#include "object.hpp"
#include <unordered_map>

namespace aw::ui {

class XMLObject : public Object<XMLObject> {
public:
    static constexpr unsigned int typeId = 0x878152c9;

    explicit XMLObject(ObjectBase* parent);
    ~XMLObject() override;
    using Factory = ObjectBase* (*)(ObjectBase*);
    using Attribute = void (*)(ObjectBase*, const char*);
    using Factories = std::unordered_map<std::string, Factory>;
    using Attributes = std::unordered_map<std::string, std::vector<Attribute>>;
    static Factories& ObjectList();
    static Attributes& AttribList();
};

struct XMLObjectFnHolder {
    XMLObjectFnHolder(const std::string& key, XMLObject::Factory create);
    XMLObjectFnHolder(const std::string& key, XMLObject::Attribute apply);
};

} // namespace aw::ui
