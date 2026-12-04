#include "skinchanger_interface.hpp"
#include <algorithm>

namespace aw::csgo::mod::skinchanger {
EconItemDesign::EconItemDesign(const EconItemDesign&) = default;
EconItemDesign::EconItemDesign(EconItemDesign&&) noexcept = default;

OverrideBase::OverrideBase() = default;

void OverrideBase::AddEconItemDesign(EconItemDesign design) {
    auto first = std::find_if(designs.begin(), designs.end(), [&](const auto& existing) {
        return existing.definition == design.definition;
    });
    // The branch updating a match rejoins the unconditional append at RVA 0x6fc7a.
    if (first != designs.end()) *first = design;
    designs.emplace_back(design);
}
void OverrideBase::RemoveEconItemDesign(int definitionIndex) {
    auto first = std::find_if(designs.begin(), designs.end(), [&](const auto& design) {
        return design.definition->index == definitionIndex;
    });
    if (first != designs.end()) designs.erase(first);
}
void OverrideBase::ResetEconItemDesign() { designs.clear(); }
}
