#include "lib_gui.hpp"
#include "context.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-ui-x86/context.hpp"
#include "../aw-ui-x86/objectmgr.hpp"
#include "../aw-ui-x86/tablist.hpp"

namespace aw::lua {
GuiObjectHandle::GuiObjectHandle(LibGui* owner, int index) : owner(owner), index(index) {}
aw::ui::ObjectBase* GuiObjectHandle::Get() const { return owner ? owner->GetObject(index) : nullptr; }

GuiObjectHandle LibGui::AddObject(aw::ui::ObjectBase* object, bool owned) {
    int freeSlot = -1;
    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        if (objects[i].object == object && objects[i].owned == owned) return {this, i};
        if (!objects[i].object && freeSlot < 0) freeSlot = i;
    }
    if (freeSlot < 0) {
        freeSlot = static_cast<int>(objects.size());
        objects.push_back({object, owned});
    } else {
        objects[freeSlot] = {object, owned};
    }
    return {this, freeSlot};
}

aw::ui::ObjectBase* LibGui::GetObject(int index) {
    return index >= 0 && static_cast<std::size_t>(index) < objects.size() ? objects[index].object : nullptr;
}

GuiObjectHandle LibGui::RegisterObject(const std::string& script, aw::ui::ObjectBase* object) {
    auto handle = AddObject(object, true);
    object->SetFlag(aw::ui::ObjectFlag::ScriptCreated, true, false);
    scripts[script].push_back(handle);
    if (auto* manager = gui->LockObjects()) manager->RegisterObject(object, false);
    gui->UnlockObjects();
    return handle;
}

void LibGui::UnregisterObject(GuiObjectHandle handle) {
    auto* object = handle.Get();
    if (!object) return;
    auto& slot = objects[handle.index];
    if (object->GetFlag(aw::ui::ObjectFlag::ScriptCreated) && slot.owned) {
        if (auto* manager = gui->LockObjects()) manager->DeleteObject(object);
        gui->UnlockObjects();
    }
    slot.object = nullptr;
}
void LibGui::RemoveObject(GuiObjectHandle handle) { UnregisterObject(handle); }

void LibGui::OnLoadScript(LoadScript&) {}

void LibGui::OnIsScriptRunning(IsScriptRunning& event) {
    if (scripts.contains(std::string(event.name))) event.running = true;
}
void LibGui::OnUnloadScript(UnloadScript& event) {
    auto unload = [&](const std::vector<GuiObjectHandle>& handles) {
        for (auto it = handles.rbegin(); it != handles.rend(); ++it) UnregisterObject(*it);
    };
    if (event.name.empty()) {
        for (const auto& entry : scripts) unload(entry.second);
        scripts.clear();
    } else if (auto it = scripts.find(std::string(event.name)); it != scripts.end()) {
        unload(it->second);
        scripts.erase(it);
    }
}

aw::ui::Tablist* RecursiveFindTablist(aw::ui::ObjectBase* root) {
    while (root && root->GetType() != aw::ui::Tablist::typeId) {
        const auto& children = root->GetChildren();
        root = children.empty() ? nullptr : children.front();
    }
    return static_cast<aw::ui::Tablist*>(root);
}
} // namespace aw::lua
