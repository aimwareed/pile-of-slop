#pragma once
#include "reference.hpp"
#include "../aw-ui-x86/object.hpp"

namespace aw::lua {
class Context;
class GuiCustom : public aw::ui::Object<GuiCustom> {
public:
    static constexpr unsigned int typeId = static_cast<unsigned int>(-480849743);
    GuiCustom(aw::ui::ObjectBase* parent, Context* owner, std::string_view key,
              short x, short y, short width, short height, Reference&& update, Reference&& save, Reference&& load);
    void Update(aw::ui::ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view text) override;
private:
    Context* owner;
    Reference updateFn, saveFn, loadFn;
};
} // namespace aw::lua
