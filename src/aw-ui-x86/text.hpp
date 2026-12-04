#pragma once
#include "object.hpp"
#include "textedit.hpp"

namespace aw::ui {
class Text : public Object<Text> {
public:
    static constexpr unsigned int typeId = 995891428;
    explicit Text(ObjectBase* parent);
    bool AllowVarHelper() override;
    void SetText(std::string_view text) { editor.SetText(text); }
    void Update(ObjectUpdate& update) override;
private:
    friend class XMLDocument;
    component::TextEdit editor;
};
} // namespace aw::ui
