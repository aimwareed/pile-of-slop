#include "bind.hpp"
#include <algorithm>

namespace aw::ui {
BindSwitch::BindSwitch() = default;
BindSwitch::BindSwitch(const BindSwitch&) = default;
BindSwitch::BindSwitch(BindSwitch&&) = default;
BindSwitch::~BindSwitch() = default;

BindSwitch* BindSwitchBase::FindOrAddSlot(int index) {
    if (index >= static_cast<int>(slots.size())) slots.resize(static_cast<std::size_t>(index) + 1);
    return slots.data() + index;
}

namespace {
void addBinding(BindSwitchBase& key, const std::string& name, std::string* values) {
    for (auto& slot : key.slots) {
        if (slot.name == name) {
            std::copy_n(values, 2, slot.values);
            break;
        }
    }
    // Both add routines also append a slot after updating an existing match.
    BindSwitch entry;
    entry.name = name;
    std::copy_n(values, 2, entry.values);
    key.slots.push_back(entry);
}

bool hasBinding(const BindSwitchBase& key, const std::string& name) {
    return std::any_of(key.slots.begin(), key.slots.end(), [&](const auto& slot) {
        return slot.name == name && (!slot.values[0].empty() || !slot.values[1].empty());
    });
}
}

void BindSystem::AddBindHold(hk::Button key, const std::string& name, std::string* values) {
    addBinding(holds[static_cast<unsigned>(key)], name, values);
}
void BindSystem::AddBindToggle(hk::Button key, const std::string& name, std::string* values) {
    addBinding(toggles[static_cast<unsigned>(key)], name, values);
}
bool BindSystem::IsBindHold(hk::Button key, const std::string& name) {
    return hasBinding(holds[static_cast<unsigned>(key)], name);
}
bool BindSystem::IsBindToggle(hk::Button key, const std::string& name) {
    return hasBinding(toggles[static_cast<unsigned>(key)], name);
}
void BindSystem::RemoveBind(hk::Button key, const std::string& name) {
    const auto index = static_cast<unsigned>(key);
    auto remove = [&](BindSwitchBase& bindings) {
        bool allMatched = true;
        for (auto& slot : bindings.slots) {
            if (slot.name == name) slot.name.clear();
            else allMatched = false;
        }
        if (allMatched) bindings.slots.clear();
    };
    remove(holds[index]);
    remove(toggles[index]);
}
} // namespace aw::ui
