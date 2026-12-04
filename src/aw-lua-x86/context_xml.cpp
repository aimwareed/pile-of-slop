#include "context.hpp"
#include "gui_button.hpp"
#include "gui_custom.hpp"
#include "state.hpp"
#include "../aw-ui-x86/xmldocument.hpp"
#include <utility>

namespace aw::lua {
void Context::OnXMLOverride(aw::ui::XMLOverrideCreator& event) {
    if (event.object) return;
    const std::string_view tag(event.tag);
    if (tag == "Button") {
        if (auto* click = event.attributes->Find("click")) {
            State stack(Lock());
            event.object = new GuiButton(event.parent, this, stack.GetGlobal(click->value));
            Unlock();
        }
    } else if (tag == "Custom") {
        auto* update = event.attributes->Find("update");
        if (!update) return;
        auto* load = event.attributes->Find("load");
        auto* save = event.attributes->Find("save");
        State stack(Lock());
        auto consume = [&](XMLAttribute* attribute) {
            if (!attribute) return Reference{};
            auto value = stack.GetGlobal(attribute->value);
            attribute->name = nullptr;
            return value;
        };
        auto updateFn = consume(update);
        auto loadFn = consume(load);
        auto saveFn = consume(save);
        event.object = new GuiCustom(event.parent, this, {}, 0, 0, 64, 64,
                                     std::move(updateFn), std::move(saveFn), std::move(loadFn));
        Unlock();
    }
}
} // namespace aw::lua
