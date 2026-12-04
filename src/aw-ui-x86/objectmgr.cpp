#include "objectmgr.hpp"
#include "objectupdate.hpp"
#include "window.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-hk-x86/inputbase.hpp"

#include <algorithm>
#include <utility>

namespace aw::ui {

bool ObjectOrder::operator()(const ObjectBase* a, const ObjectBase* b) const {
    return a->fullName < b->fullName;
}

std::size_t ObjectHasher::operator()(unsigned int id) const {
    return id;
}

ObjectMgr::ObjectMgr() : locked(nullptr), updatedLock(nullptr), topMost(nullptr), hoveredWindow(nullptr) {
    SetFlag(ObjectFlag::PhysicalChildPositions, true, false);
}

void ObjectMgr::DeleteObject(ObjectBase* object) {
    deletionQueue.push_back(object);
}

ObjectBase* ObjectMgr::FindObject(std::string_view name) {
    if (name.empty()) return nullptr;
    auto it = byId.find(aw::Crc32StrLower(name.data(), name.size()));
    if (it == byId.end()) return nullptr;
    ObjectBase* object = it->second;
    return aw::AnsiLowerCompare(object->fullName, name) ? object : nullptr;
}

std::string ObjectMgr::GetFullname(ObjectBase* object) {
    if (object->shortName.empty()) return {};
    std::string result = object->shortName;
    result.reserve(128);
    for (auto* parent = object->parent; parent; parent = parent->parent) {
        if (parent->GetFlag(ObjectFlag::OmitFromFullName) || parent->shortName.empty()) continue;
        result.insert(result.begin(), '.');
        result.insert(0, parent->shortName);
    }
    return result;
}

unsigned int ObjectMgr::GetObjectId(ObjectBase* object) {
    if (object->id) return object->id;
    auto name = GetFullname(object);
    if (!name.empty()) {
        object->id = aw::Crc32StrLower(name.data(), name.size());
        object->fullName = std::move(name);
    }
    return object->id;
}

void ObjectMgr::RegisterObject(ObjectBase* object, bool recursive) {
    const unsigned int id = GetObjectId(object);
    ordered.insert(object);
    if (id && byId.find(id) == byId.end()) byId[id] = object;
    if (recursive) {
        for (auto* child : object->children) RegisterObject(child, true);
    }
}

void ObjectMgr::UnregisterObject(ObjectBase* object, bool recursive) {
    ordered.erase(object);
    const unsigned int id = GetObjectId(object);
    if (id && byId[id] == object) byId.erase(id);
    if (recursive) {
        for (auto* child : object->children) UnregisterObject(child, true);
    }
}

void ObjectMgr::ProcessDeletionQueue() {
    for (auto* object : deletionQueue) {
        if (object == locked) locked = nullptr;
        object->parent->UnlinkChildren(object);
        UnregisterObject(object, false);
        delete object;
    }
    deletionQueue.clear();
}

void ObjectMgr::SetObjectLock(ObjectBase* object) {
    if (!object || !locked) locked = object;
}

void ObjectMgr::UpdateObject(ObjectBase* object) {
    if (object == locked) updatedLock = object;
}

void ObjectMgr::UpdateTopMostObject() {
    if (children.empty() || children.back() == topMost) return;
    auto it = std::find(children.begin(), children.end(), topMost);
    if (it != children.end()) std::rotate(it, it + 1, children.end());
}

void ObjectMgr::Update(ObjectUpdate& update) {
    ProcessDeletionQueue();
    if (!children.empty()) {
        topMost = children.back();
        hoveredWindow = nullptr;
        for (auto* child : children) {
            if (child->GetType() == Window::typeId && static_cast<Window*>(child)->open
                && child->CalcRect(update).IsOver(update.cursor)) {
                hoveredWindow = child;
            }
        }
        if (update.input->IsButtonPressed(hk::Button::Mouse1)) topMost = hoveredWindow;
        UpdateTopMostObject();
    }
    updatedLock = nullptr;
    ObjectBase::Update(update);
    if (locked != updatedLock) locked = nullptr;
    UpdateTopMostObject();
    ProcessDeletionQueue();
}

} // namespace aw::ui
