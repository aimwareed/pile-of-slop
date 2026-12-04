#include "itemsystem.hpp"
#include "interface.hpp"
#include <cstring>

namespace aw::csgo::sdk {
IVGuiLocalize* IVGuiLocalize::s_ptr = GetDynamic();
IVGuiLocalize* IVGuiLocalize::Get() { return s_ptr; }
IVGuiLocalize* IVGuiLocalize::GetDynamic() {
    return static_cast<IVGuiLocalize*>(GetModuleInterface(0x041777fd, 0x0e46c0e9));
}
EconItemSchema* s_itemSystem;
EconItemSchema* GetItemSystem() { return s_itemSystem; }

const wchar_t* EconItemDefinition::GetLocalizedName() {
    auto* localize = IVGuiLocalize::Get();
    return localize->vtable->find(localize, localizationToken);
}
AlternateIconData* EconItemSchema::GetAlternateIconData(int slot) {
    return slot >= 0 && slot < icons.count ? &icons.nodes[slot].value : nullptr;
}
EconItemDefinition* EconItemSchema::GetItemDefinition(int slot) { return items.nodes[slot].value; }
EconItemDefinition* EconItemSchema::GetItemDefinitionByIndex(int index) {
    for (int i = 0; i < items.count; ++i) {
        auto* item = items.nodes[i].value;
        if (item && item->index == index) return item;
    }
    return nullptr;
}
EconItemDefinition* EconItemSchema::GetItemDefinitionByName(const char* name) {
    for (int i = 0; i < items.count; ++i) {
        auto* item = items.nodes[i].value;
        if (item && std::strcmp(item->name, name) == 0) return item;
    }
    return nullptr;
}
PaintKit* EconItemSchema::GetPaintKitDefinition(int slot) {
    return slot >= 0 && slot < paintKits.count ? paintKits.nodes[slot].value : nullptr;
}
StickerKit* EconItemSchema::GetStickerKitDefinition(int slot) {
    return slot >= 0 && slot < stickers.count ? stickers.nodes[slot].value : nullptr;
}
}
