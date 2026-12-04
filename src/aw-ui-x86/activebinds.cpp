#include "activebinds.hpp"
#include "checkbox.hpp"
#include "combobox.hpp"
#include "context.hpp"
#include "keybox.hpp"
#include "multibox.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "radio.hpp"
#include "resources.hpp"
#include "slider.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"
#include <algorithm>
#include <climits>
#include <fmt/format.h>

namespace aw::ui {
ActiveBindsWindow::ActiveBindsWindow(Context* context) : Window(context) {
    SetIcon(context->resources->keyboardIcon, 0.75f);
    SetName("Binds", "bind");
    SetRect(0, 0, 256, 256);
    headerHeight = 18;
    showFooter = false;
    resizable = false;
    list = std::make_unique<ActiveBinds>(this);
}
ActiveBinds::ActiveBinds(ObjectBase* parent) : Object(parent),
    bindings(GetModuleMgr()->FindOrCreateModule<BindSystem>()),
    input(GetModuleMgr()->FindOrCreateModule<hk::InputBase>()),
    ui(GetModuleMgr()->FindOrCreateModule<Context>()) {
    SetName("", "list");
    SetRect(0, 0, 32, 32);
}
void ActiveBinds::SetNamingStyle(int style) { namingStyle = style; }

template<class T>
void ActiveBinds::CollectBinds(std::vector<BindItem>& items, std::array<T, 256>& keys) {
    for (unsigned i = 0; i < keys.size(); ++i)
        for (auto& slot : keys[i].slots)
            if (!slot.name.empty()) items.push_back({slot.name, input->GetButtonName(static_cast<hk::Button>(i))});
}
std::string ActiveBinds::BuildName(ObjectBase* object) {
    std::string label = object->name;
    for (auto* ancestor = object->parent; ancestor && ancestor->GetType() != Window::typeId; ancestor = ancestor->parent) {
        if (ancestor->name.empty()) continue;
        label.insert(0, ancestor->name + " / ");
        if (namingStyle == 3) break;
    }
    return label;
}
std::string ActiveBinds::ValueText(ObjectBase* object) {
    switch (object->GetType()) {
    case Checkbox::typeId: return static_cast<Checkbox*>(object)->button.checked ? "On" : "Off";
    case Slider::typeId: return fmt::to_string(static_cast<Slider*>(object)->GetValue());
    case Keybox::typeId: return input->GetButtonName(static_cast<Keybox*>(object)->value);
    case Combobox::typeId: {
        auto* box = static_cast<Combobox*>(object);
        const auto i = static_cast<unsigned>(box->GetValue());
        return i < box->options.size() ? box->options[i] : std::string{};
    }
    case Radio::typeId: {
        auto* radio = static_cast<Radio*>(object);
        const auto i = static_cast<unsigned>(radio->GetValue());
        return i < radio->options.size() ? radio->options[i] : std::string{};
    }
    case Multibox::typeId: return "Multiple";
    default: return {};
    }
}
void ActiveBinds::Update(ObjectUpdate& update) {
    std::vector<BindItem> items;
    CollectBinds(items, bindings->toggles);
    CollectBinds(items, bindings->holds);
    auto* window = parent->GetType() == Window::typeId ? static_cast<Window*>(parent) : nullptr;
    if (window) {
        rect.w = window->GetRect().w;
        rect.h = window->GetRect().h - window->GetHeaderHeight() - window->GetFooterHeight();
    }
    auto box = CalcRect(update);
    box.Margin(update.CalcDpi(8));
    int height = 0, width = 0;
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    auto* font = update.resources->semiboldFont.Get();
    for (auto& item : items) {
        auto* object = ui->objectMgr->FindObject(item.name);
        if (!object) continue;
        gfx::CanvasText label(list, font);
        const auto caption = namingStyle == 1 ? item.name : BuildName(object);
        label.SetText(caption.c_str());
        label.SetColor({255, 255, 255, 255});
        label.Draw(Coord{box.x, box.y + height});
        gfx::CanvasText value(list, font);
        const auto text = ValueText(object);
        value.SetText(text.c_str());
        value.SetColor({255, 255, 255, 255});
        value.Draw(Coord{box.x + box.w - value.GetWidth(INT_MAX), box.y + height});
        width = std::max(width, label.GetWidth(INT_MAX) + value.GetWidth(INT_MAX));
        height += font->GetHeight() + update.CalcDpi(5);
    }
    if (window) {
        window->SetWidth(std::max(256, update.dpi->PhysicalToVirtual(width) + 64));
        window->SetHeight(window->GetHeaderHeight() + window->GetFooterHeight() + update.dpi->PhysicalToVirtual(height) + 8);
    }
}
} // namespace aw::ui
