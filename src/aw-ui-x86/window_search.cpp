#include "window_components.hpp"
#include "combobox.hpp"
#include "context.hpp"
#include "listbox.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "resources.hpp"
#include "tablist.hpp"
#include "window.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-gfx-x86/canvas_roundrect.hpp"
#include "../aw-gfx-x86/canvas_text.hpp"
#include "../aw-gfx-x86/rendercontext.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace aw::ui::component {

WindowSearch::WindowSearch(Window* window) : owner(window) {}

bool WindowSearch::CompareString(std::string_view label, std::string_view query) {
    std::string lower(label);
    aw::AnsiLower(lower);
    return std::strstr(lower.c_str(), query.data()) != nullptr;
}

std::string WindowSearch::ConstructObjectPath(ObjectBase* object) {
    std::vector<std::string> names;
    for (; object; object = object->parent) {
        if (!object->name.empty()) names.push_back(object->name);
    }
    std::string path;
    for (auto i = names.rbegin(); i != names.rend(); ++i) {
        if (!path.empty()) path += " / ";
        path += *i;
    }
    return path;
}

void WindowSearch::FoundObject(ObjectBase* object) {
    if (object->parent && std::find(results.begin(), results.end(), object) == results.end())
        results.push_back(object);
}

void WindowSearch::SearchObjects(std::string_view query, ObjectBase* object) {
    if (CompareString(object->name, query) || CompareString(object->shortName, query)) FoundObject(object);
    if (object->GetType() == Combobox::typeId) {
        for (const auto& option : static_cast<Combobox*>(object)->options) {
            if (CompareString(option, query)) {
                FoundObject(object);
                return;
            }
        }
    }
    if (object->GetType() == Listbox::typeId) {
        for (const auto& entry : static_cast<Listbox*>(object)->entries) {
            if (CompareString(entry.name, query)) {
                FoundObject(object);
                return;
            }
        }
    }
    for (auto* child : object->children) SearchObjects(query, child);
}

void WindowSearch::Update(ObjectUpdate& update) {
    editor.Update(update);
    if (previousQuery != editor.text) {
        previousQuery = editor.text;
        std::string query(editor.text);
        aw::AnsiLower(query);
        results.clear();
        if (query.size() >= 3) SearchObjects(query, owner);
    }
    if (editor.focused || !results.empty()) update.objectMgr->SetObjectLock(owner);
    else if (update.objectMgr->locked == owner) update.objectMgr->SetObjectLock(nullptr);
}

void WindowSearch::PostUpdate(ObjectUpdate& update) {
    if (results.empty()) return;
    const int rowHeight = update.CalcDpi(24);
    const int padding = update.CalcDpi(8);
    const int count = static_cast<int>(results.size());
    const int visible = std::min(count, 8);
    Rect area{editor.bounds.x, editor.bounds.y + update.CalcDpi(32), editor.bounds.w, rowHeight * visible};
    scroll.SetRect(area, {area.x, area.y, area.w, rowHeight * count});
    scroll.Update(update);
    const int x = area.x + scroll.offset.x;
    int y = area.y + scroll.offset.y;
    area.y -= padding;
    auto* list = update.render ? &update.render->GetRenderList() : nullptr;
    gfx::CanvasRoundRect popup(list);
    popup.SetRoundFactor(static_cast<float>(update.CalcDpi(4)));
    popup.SetColor({20, 21, 22, 150});
    popup.Draw(area, true);
    const bool scrollbar = scroll.IsScrollShown();
    area.w -= scrollbar ? 2 * padding : padding;

    int hovered = -1;
    if (area.IsOver(update.cursor)) {
        hovered = std::clamp((update.cursor.y - scroll.offset.y - area.y) / rowHeight, 0, visible - 1);
        Rect row{area.x, area.y + hovered * rowHeight, area.w + (scrollbar ? 0 : padding), rowHeight};
        row.Margin(update.CalcDpi(1));
        gfx::CanvasRoundRect highlight(list);
        highlight.SetColor({80, 81, 82, 127});
        highlight.SetRoundFactor(static_cast<float>(update.CalcDpi(3)));
        highlight.Draw(row, true);
        if (update.input->IsButtonPressed(hk::Button::Mouse1)) {
            auto* result = results[hovered];
            auto* child = result;
            for (auto* parent = child->parent; parent; parent = parent->parent) {
                if (parent->GetType() == Tablist::typeId)
                    static_cast<Tablist*>(parent)->tabList.SetActiveTabObject(child);
                if (parent->GetType() == Window::typeId)
                    static_cast<Window*>(parent)->headerTabs->SetActiveTabObject(child);
                child = parent;
            }
            constexpr unsigned int multiboxType = 1156345171;
            auto* target = result->parent->GetType() == multiboxType ? result->parent : result;
            owner->HighlightObject(target, static_cast<float>(owner->context->timer.GetElapsedSeconds()));
            results.clear();
            editor.Clear();
        }
    } else {
        textScroll = 0;
        if (update.input->IsButtonPressed(hk::Button::Mouse1) && !editor.focused) {
            results.clear();
            editor.Clear();
        }
    }
    if (hoveredResult != hovered) {
        textScroll = 0;
        hoveredResult = hovered;
    }
    gfx::AutoScissorScope clip(update.render, gfx::Scissor(area));
    constexpr int allChars = std::numeric_limits<int>::max();
    for (int i = 0; i < static_cast<int>(results.size()) && i < visible + 2; ++i) {
        const auto path = ConstructObjectPath(results[i]);
        gfx::CanvasText label(list, update.resources->labelFont.Get());
        label.SetText(path.c_str());
        int offset = std::max(0, label.GetWidth(allChars) + 2 * padding - editor.bounds.w);
        if (i == hovered) {
            textScroll = offset > textScroll ? textScroll + update.deltaSeconds * 60.0f : static_cast<float>(offset);
            offset = static_cast<int>(textScroll);
        }
        label.Draw(static_cast<float>(x + padding - offset), static_cast<float>(y), allChars);
        y += rowHeight;
    }
}

} // namespace aw::ui::component
