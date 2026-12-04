#pragma once
#include <array>
#include <string>
#include <vector>

namespace aw::csgo::sdk { class EconItemDefinition; class PaintKit; class StickerKit; }
namespace aw::csgo::ui {
struct SkinChangerItem {
    int catalogIndex;
    sdk::EconItemDefinition* definition;
    std::vector<sdk::PaintKit*> paints;
    std::vector<sdk::StickerKit*> stickers;
};
struct SkinSavedItem {
    SkinChangerItem* item = nullptr;
    int paintIndex = 0;
    std::array<int, 5> stickers{-1};
    float wear = 1;
    std::string seed, statTrak, customName;
    std::string GenerateName();
};
#if defined(_MSC_VER) && defined(_M_IX86) && _ITERATOR_DEBUG_LEVEL == 0
static_assert(sizeof(SkinChangerItem) == 32 && sizeof(SkinSavedItem) == 104);
#endif
}
