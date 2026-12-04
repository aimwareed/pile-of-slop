#pragma once
namespace aw::lua::ui { class LuaScriptsTab; }
#include "object.hpp"
#include "textedit.hpp"

namespace aw::ui {
struct EditboxUpdate {
    ObjectUpdate& update;
    Rect bounds;
};

class Editbox : public Object<Editbox> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-488518437);
    explicit Editbox(ObjectBase* parent);
    const std::string& GetText() const { return editor.text; }
    void SetText(std::string_view text) { editor.SetText(text); }
    void Update(ObjectUpdate& update) override;
    void Load(std::string_view value) override;
    std::string Save() override;
    void Reset() override;
protected:
    friend class ConfigurationTab;
    friend class aw::lua::ui::LuaScriptsTab;
    void UpdateAndDraw(EditboxUpdate& frame);
    component::TextEdit editor;
};
} // namespace aw::ui
