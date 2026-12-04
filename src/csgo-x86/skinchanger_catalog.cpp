#include "skinchanger.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/string.hpp"
#include "../aw-core-x86/thread.hpp"
#include "../aw-ui-x86/combobox.hpp"
#include "../csgo-sdk-x86/keyvalues.hpp"
#include "../csgo-ui-x86/menu_pages.hpp"

namespace aw::csgo::mod::impl {
using skinchanger::EconItemType;

std::vector<skinchanger::EconItemDesignable>& SkinChanger::GetEconItemDesignableList() { return designable; }
EconItemType SkinChanger::GetItemDefinitionType(int index) { return types[index]; }
EconItemType SkinChanger::GetItemDefinitionType(sdk::EconItemDefinition* definition) {
    return GetItemDefinitionType(definition->index);
}

void SkinChanger::Initialize() {
    while (!sdk::GetItemSystem()->CatalogReady()) ThreadSleep(100);
    for (int i = 0; i < sdk::GetItemSystem()->ItemCount(); ++i) {
        auto* definition = sdk::GetItemSystem()->GetItemDefinition(i);
        if (!definition || !definition->GetLocalizedName() || definition->index < 0) continue;
        auto* keys = definition->vtable->keyValues(definition);
        if (!keys) continue;
        const auto name = Crc32Str(definition->name);
        const auto slot = Crc32Str(keys->GetString("item_slot", ""));
        const auto itemClass = Crc32Str(keys->GetString("item_class", ""));
        const auto craftClass = Crc32Str(keys->GetString("craft_class", ""));
        if (craftClass == 1764992998u) {
            if (slot == static_cast<unsigned>(-751250045) || slot == 1793123249u || slot == 784195118u ||
                itemClass == static_cast<unsigned>(-497185852)) continue;
            types[definition->index] = EconItemType::Weapon;
        } else if (itemClass == 1375802202u) {
            if (slot == static_cast<unsigned>(-785617264)) {
                if (name == static_cast<unsigned>(-806780258) || name == 1437259528u) continue;
                types[definition->index] = EconItemType::Player;
            } else if (slot == 329005233u) {
                if (name == 858337312u || name == static_cast<unsigned>(-705935738)) continue;
                types[definition->index] = EconItemType::Wearable;
            }
        }
        if (types[definition->index] != EconItemType::Unknown) AddToEconItemDesignable(definition);
    }
}

void SkinChanger::AddToEconItemDesignable(sdk::EconItemDefinition* definition) {
    skinchanger::EconItemDesignable entry{};
    entry.catalogIndex = static_cast<int>(designable.size());
    entry.definition = definition;
    auto* schema = sdk::GetItemSystem();
    for (int i = 0; i < schema->StickerKitCount(); ++i)
        if (auto* sticker = schema->GetStickerKitDefinition(i)) entry.stickers.push_back(sticker);

    std::string_view itemName = definition->name;
    for (int i = 0; i < schema->AlternateIconCount(); ++i) {
        auto* icon = schema->GetAlternateIconData(i);
        if (!icon || !icon->path) continue;
        std::string_view path = icon->path;
        const auto start = path.find(itemName);
        if (start == path.npos || start + itemName.size() >= path.size()) continue;
        auto suffix = path.substr(start + itemName.size() + 1);
        if (suffix.size() < 6 || suffix.back() != 't') continue;
        suffix.remove_suffix(6);
        for (int j = 0; j < schema->PaintKitCount(); ++j) {
            auto* paint = schema->GetPaintKitDefinition(j);
            if (paint && suffix == paint->name) entry.paints.push_back(paint);
        }
    }
    if (types[definition->index] != EconItemType::Weapon || !entry.paints.empty())
        designable.push_back(entry);
}

void SkinChanger::OnInit(CommonInit&) {
    Initialize();
    const auto catalog = GetEconItemDesignableList();
    auto& menu = *g_menuVisualsSkins;
    std::vector<std::string> names;
    for (const auto& entry : catalog) {
        const auto* name = entry.definition->GetLocalizedName();
        if (!name) continue;
        ui::SkinChangerItem item{entry.catalogIndex, entry.definition, {}, {}};
        for (auto* paint : entry.paints) item.paints.push_back(paint);
        for (auto* sticker : entry.stickers) item.stickers.push_back(sticker);
        menu.items.push_back(item);
        names.push_back(UTF16ToUTF8(name));
    }
    menu.item->SetOptions(names);
    menu.InitializeSkins();
}
}
