#pragma once
#include "../aw-ui-x86/button.hpp"
#include "../aw-ui-x86/checkbox.hpp"
#include "../aw-ui-x86/groupbox.hpp"
#include <array>
#include <memory>

namespace aw::lua { class Context; }
namespace aw::lua::ui {
class LuaSecurityGroup : public aw::ui::Groupbox {
public:
    explicit LuaSecurityGroup(aw::ui::ObjectBase* parent);
    void LoadPermissions();
    void SavePermissions();
private:
    void ReadCheckboxes();
    std::array<std::unique_ptr<aw::ui::Checkbox>, 5> options;
    std::unique_ptr<aw::ui::Button> save;
    aw::lua::Context* luaContext;
};
} // namespace aw::lua::ui
