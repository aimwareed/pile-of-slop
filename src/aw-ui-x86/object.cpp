#include "object.hpp"
#include "context.hpp"
#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "tab.hpp"
#include "window.hpp"
#include "xmlobject.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/string.hpp"

#include <fmt/core.h>

#include <algorithm>
#include <utility>

namespace aw::ui {
namespace {
// Immediate return values in the corresponding Object<T>::GetType bodies.
constexpr unsigned int tablistType = 0x846f7c8f;
constexpr unsigned int groupboxType = 0xb5fa606a;

unsigned int flagMask(ObjectFlag flag) {
    return 1u << (static_cast<unsigned int>(flag) & 31);
}
}

ObjectBase::ObjectBase(ObjectBase* parent) : context(parent->context), parent(parent) {
    parent->children.push_back(this);
    rect.w = detail::subtractPixels(parent->rect.w, 32);
}

ObjectBase::~ObjectBase() = default;
unsigned int ObjectBase::GetType() { return 0; }
std::string ObjectBase::Save() { return {}; }
void ObjectBase::Load(std::string_view) {}
void ObjectBase::Reset() {}
void ObjectBase::SetDefault() {}
bool ObjectBase::AllowVarHelper() { return true; }

void ObjectBase::Delete() {
    context->objectMgr->DeleteObject(this);
}

void ObjectBase::DeleteAllChildren(ObjectBase* root) {
    for (auto* child : root->children) DeleteAllChildren(child);
    root->Delete();
}

void ObjectBase::DeleteAllChildren() {
    for (auto* child : children) DeleteAllChildren(child);
    children.clear();
}

void ObjectBase::UnlinkChildren(ObjectBase* child) {
    auto found = std::find(children.begin(), children.end(), child);
    if (found != children.end()) children.erase(found);
}

ObjectBase* ObjectBase::FindChildById(unsigned int wanted, bool descend) {
    for (auto* child : children) {
        if (child->id == wanted) return child;
    }
    for (auto* child : children) {
        if (child->id == 0 || descend) {
            if (auto* found = child->FindChildById(wanted, false)) return found;
        }
    }
    return nullptr;
}

ObjectBase* ObjectBase::FindChildByName(std::string_view wanted, bool descend) {
    for (auto* child : children) {
        if (child->GetType() == tablistType) {
            for (auto* tab : child->children) {
                if (AnsiLowerCompare(tab->name, wanted)) return tab;
            }
        }
        if (AnsiLowerCompare(child->name, wanted)) return child;
    }
    if (descend) {
        for (auto* child : children) {
            if (auto* found = child->FindChildByName(wanted, false)) return found;
        }
    }
    return nullptr;
}

ObjectBase* ObjectBase::FindChildByShortName(std::string_view wanted, bool descend) {
    if (GetType() == XMLObject::typeId) {
        for (auto* child : children) {
            if (auto* found = child->FindChildByShortName(wanted, false)) return found;
        }
        return nullptr;
    }
    std::string key;
    if (!fullName.empty()) key = fullName + ".";
    key += std::string(wanted);
    return FindChildById(Crc32(key.data(), static_cast<unsigned int>(key.size())), descend);
}

ObjectBase* ObjectBase::FindChild(std::string_view wanted, bool descend) {
    if (auto* found = FindChildByShortName(wanted, descend)) return found;
    return FindChildByName(wanted, descend);
}

bool ObjectBase::GetFlag(ObjectFlag flag) { return (flags & flagMask(flag)) != 0; }

void ObjectBase::SetFlag(ObjectFlag flag, bool enabled, bool recursive) {
    if (enabled) flags |= flagMask(flag);
    else flags &= ~flagMask(flag);
    if (recursive) {
        for (auto* child : children) child->SetFlag(flag, enabled, true);
    }
}

const Rect& ObjectBase::GetRect() { return rect; }
void ObjectBase::SetRect(const Rect& value) { rect = value; }

void ObjectBase::SetRect(int x, int y, int width, int height) {
    rect.x = x;
    rect.y = y;
    rect.w = width;
    if (!rect.h || rect.h == automatic || height != automatic) rect.h = height;
}

void ObjectBase::SetPos(const Coord& pos) { SetPos(pos.x, pos.y); }
void ObjectBase::SetPos(int x, int y) { rect.x = x; rect.y = y; }
void ObjectBase::SetDescription(std::string_view value) { description = value; }
void ObjectBase::SetShortName(std::string_view value) { shortName = value; }
void ObjectBase::SetName(std::string_view value) { name = value; }

void ObjectBase::SetName(std::string_view value, std::string_view shortValue) {
    name = value;
    shortName = shortValue;
}

void ObjectBase::ResetChildren() {
    for (auto* child : children) child->ResetChildren();
    Reset();
}

void ObjectBase::LoadChecked(std::string_view value) {
    if (GetFlag(ObjectFlag::Restricted)) context->commands->Printf(fmt::format("{} is restricted.\n", fullName));
    else Load(value);
}

std::string ObjectBase::SaveToCommand(bool recursive) {
    std::string result;
    // The original calls the virtual a second time to obtain the value to append.
    const std::string saved = Save();
    if (!saved.empty()) {
        auto value = Save();
        result += (fullName + " " + std::move(value)).append("\n");
    }
    if (recursive) {
        for (auto* child : children) result += child->SaveToCommand(true);
    }
    return result;
}

Rect ObjectBase::CalcRect(ObjectUpdate& update) {
    auto position = [&](const int& offset, const int& origin) {
        if (offset == automatic) return origin;
        int delta;
        if (parent && !parent->GetFlag(ObjectFlag::PhysicalChildPositions) &&
            (parent->GetType() != XMLObject::typeId ||
             (parent->parent && !parent->parent->GetFlag(ObjectFlag::PhysicalChildPositions)))) {
            delta = update.CalcDpi(offset);
        } else {
            delta = offset;
        }
        return detail::addPixels(origin, delta);
    };
    Rect result;
    result.x = position(rect.x, update.origin.x);
    result.w = update.CalcDpi(rect.w);
    result.y = position(rect.y, update.origin.y);
    result.h = update.CalcDpi(rect.h);
    return result;
}

void ObjectBase::Update(ObjectUpdate& update) { UpdateChildren(update, true); }

void ObjectBase::UpdateChildren(ObjectUpdate& update, bool layout) {
    const Rect bounds = CalcRect(update);
    if (layout) update.origin = {bounds.x, bounds.y};
    auto inset = [&] {
        update.origin.x = detail::addPixels(update.origin.x, update.CalcDpi(16));
        update.origin.y = detail::addPixels(update.origin.y, update.CalcDpi(16));
    };
    if (GetType() == Window::typeId && !children.empty() && children.front()->GetType() != tablistType) inset();
    if (GetType() == Tab::typeId && (parent->GetType() == Window::typeId ||
        (!children.empty() && children.front()->GetType() != groupboxType))) inset();

    Coord extent;
    int spacing = 0;
    for (auto* child : children) {
        if (!child || child->GetFlag(ObjectFlag::Hidden)) continue;
        if (layout) {
            update.origin.y = detail::addPixels(update.origin.y, spacing);
            spacing = 0;
            if (child->rect.x != automatic) update.origin.x = bounds.x;
            if (child->rect.y != automatic) update.origin.y = bounds.y;
        }
        if (GetType() == Tab::typeId && child->GetFlag(ObjectFlag::ScrollWithTab)) {
            update.origin.x = detail::subtractPixels(update.origin.x, update.scroll.x);
            update.origin.y = detail::subtractPixels(update.origin.y, update.scroll.y);
        }
        Rect childRect = child->CalcRect(update);
        {
            ObjectChildUpdate scope(child, update, true, true);
            if (update.window) update.window->PreUpdateObject(child, update);
            child->Update(update);
            childRect.h = detail::subtractPixels(update.origin.y, childRect.y);
            if (update.window) update.window->PostUpdateObject(child, update, childRect);
            update.objectMgr->UpdateObject(child);
        }
        if (GetType() == Tab::typeId && child->GetFlag(ObjectFlag::ScrollWithTab)) {
            update.origin.x = detail::addPixels(update.origin.x, update.scroll.x);
            update.origin.y = detail::addPixels(update.origin.y, update.scroll.y);
        }
        if (layout && child->rect.h) spacing = detail::addPixels(spacing, update.CalcDpi(16));
        extent.x = std::max(extent.x, detail::subtractPixels(update.origin.x, bounds.x));
        extent.y = std::max(extent.y, detail::subtractPixels(update.origin.y, bounds.y));
    }
    updateExtent = extent;
}

} // namespace aw::ui
